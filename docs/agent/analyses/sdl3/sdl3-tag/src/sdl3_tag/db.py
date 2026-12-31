#!/usr/bin/python3

#
#   Copyright (C) 2026 Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
#
#   This program is free software: you can redistribute it and/or modify
#   it under the terms of the GNU General Public License as published by
#   the Free Software Foundation, either version 3 of the License, or
#   (at your option) any later version.
#
#   This program is distributed in the hope that it will be useful,
#   but WITHOUT ANY WARRANTY; without even the implied warranty of
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#   GNU General Public License for more details.
#
#   You should have received a copy of the GNU General Public License
#   along with this program.  If not, see <http://www.gnu.org/licenses/>.
#
#
#   File:   docs/agent/analyses/sdl3/sdl3-tag/src/sdl3_tag/db.py
#   Author: Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
#
#   Created on 2026-12-31
#


import json
import sqlite3
from collections.abc import Iterable
from pathlib import Path
from types import TracebackType

from .engine import TagEngine
from .models import ExtractedSymbol, ObjectRecord, Rule, TagCount

OPERATION_NAMES = ( "union", "intersection", "difference" )


class tag_database:
    """sqlite database reusing opengl-tag's flat schema plus SDL3 signature and doc metadata."""

    schema = """
    CREATE TABLE IF NOT EXISTS object (
        id            INTEGER PRIMARY KEY AUTOINCREMENT,
        name          TEXT NOT NULL UNIQUE,
        original_name TEXT
    );

    CREATE TABLE IF NOT EXISTS tag (
        id   INTEGER PRIMARY KEY AUTOINCREMENT,
        name TEXT NOT NULL UNIQUE
    );

    CREATE TABLE IF NOT EXISTS object_tag (
        object_id INTEGER NOT NULL REFERENCES object( id ) ON DELETE CASCADE,
        tag_id    INTEGER NOT NULL REFERENCES tag( id ) ON DELETE CASCADE,
        PRIMARY KEY ( object_id, tag_id )
    );

    CREATE TABLE IF NOT EXISTS operation (
        id_operation INTEGER PRIMARY KEY AUTOINCREMENT,
        name         TEXT NOT NULL UNIQUE
    );

    CREATE TABLE IF NOT EXISTS rule (
        position     INTEGER NOT NULL,
        id_tag       INTEGER NOT NULL REFERENCES tag( id ) ON DELETE CASCADE,
        id_operation INTEGER NOT NULL REFERENCES operation( id_operation ),
        id_target    INTEGER NOT NULL REFERENCES tag( id ) ON DELETE CASCADE,
        PRIMARY KEY ( position, id_tag )
    );

    CREATE TABLE IF NOT EXISTS symbol_meta (
        object_id     INTEGER PRIMARY KEY REFERENCES object( id ) ON DELETE CASCADE,
        kind          TEXT NOT NULL,
        header        TEXT NOT NULL,
        category      TEXT,
        since         TEXT,
        deprecated    TEXT,
        threadsafety  TEXT,
        platform_gate TEXT,
        domain_name   TEXT,
        ownership_role TEXT
    );

    CREATE TABLE IF NOT EXISTS function_signature (
        object_id           INTEGER PRIMARY KEY REFERENCES object( id ) ON DELETE CASCADE,
        return_type         TEXT,
        params_json         TEXT NOT NULL,
        receiver_handle     TEXT,
        out_params_json     TEXT NOT NULL,
        ptr_len_pairs_json  TEXT NOT NULL,
        callback_pair_json  TEXT,
        callback_shape      TEXT,
        failure_return      TEXT,
        ownership_direction TEXT
    );
    """

    def __init__( self, db_path: str | Path ):
        self._connection = sqlite3.connect( str( db_path ) )
        self._connection.row_factory = sqlite3.Row
        self._connection.execute( "PRAGMA foreign_keys = ON" )
        self._connection.executescript( self.schema )
        self._seed_operations( )
        self._connection.commit( )

    def __enter__( self ) -> "tag_database":
        return  self

    def __exit__(
        self,
        exc_type: type[ BaseException ] | None,
        exc_val: BaseException | None,
        exc_tb: TracebackType | None,
    ) -> None:
        if exc_type is None:
            self.commit( )
        self.close( )

    def commit( self ) -> None:
        self._connection.commit( )

    def close( self ) -> None:
        self._connection.close( )

    def add_objects(
        self,
        objects: Iterable[ tuple[ str, str | None ] | ObjectRecord | str ],
    ) -> None:
        params: list[ tuple[ str, str | None ] ] = [ ]
        for item in objects:
            if isinstance( item, str ):
                params.append( ( item, None ) )
            elif isinstance( item, ObjectRecord ):
                params.append( ( item.name, item.original_name ) )
            elif isinstance( item, ( tuple, list ) ):
                params.append( ( item[ 0 ], item[ 1 ] if len( item ) > 1 else None ) )
        self._connection.executemany(
            "INSERT OR IGNORE INTO object ( name, original_name ) VALUES ( ?, ? )",
            params,
        )

    def add_symbols_metadata( self, symbols: Iterable[ ExtractedSymbol ] ) -> None:
        id_map = {
            row[ "name" ]: row[ "id" ]
            for row in self._connection.execute( "SELECT id, name FROM object" )
        }
        meta_rows = [ ]
        sig_rows = [ ]
        for sym in symbols:
            obj_id = id_map.get( sym.name )
            if obj_id is None:
                continue
            meta_rows.append(
                (
                    obj_id,
                    sym.kind,
                    sym.header,
                    sym.category,
                    sym.since,
                    sym.deprecated,
                    sym.threadsafety,
                    sym.platform_gate,
                    sym.domain_name,
                    sym.ownership_role,
                )
            )
            if sym.kind == "function":
                sig_rows.append(
                    (
                        obj_id,
                        sym.return_type,
                        json.dumps( [ p._asdict( ) for p in sym.params ] ),
                        sym.receiver_handle,
                        json.dumps( list( sym.out_params ) ),
                        json.dumps( [ list( pair ) for pair in sym.ptr_len_pairs ] ),
                        json.dumps( list( sym.callback_pair ) ) if sym.callback_pair else None,
                        sym.callback_shape,
                        sym.failure_return,
                        sym.ownership_direction,
                    )
                )
        self._connection.executemany(
            """
            INSERT OR IGNORE INTO symbol_meta (
                object_id, kind, header, category, since, deprecated,
                threadsafety, platform_gate, domain_name, ownership_role
            ) VALUES ( ?, ?, ?, ?, ?, ?, ?, ?, ?, ? )
            """,
            meta_rows,
        )
        self._connection.executemany(
            """
            INSERT OR REPLACE INTO function_signature (
                object_id, return_type, params_json, receiver_handle,
                out_params_json, ptr_len_pairs_json, callback_pair_json,
                callback_shape, failure_return, ownership_direction
            ) VALUES ( ?, ?, ?, ?, ?, ?, ?, ?, ?, ? )
            """,
            sig_rows,
        )

    def add_tags( self, names: Iterable[ str ] ) -> None:
        self._connection.executemany(
            "INSERT OR IGNORE INTO tag ( name ) VALUES ( ? )",
            [ ( name, ) for name in names ],
        )

    def link_many( self, links: Iterable[ tuple[ str, str ] ] ) -> None:
        object_ids = {
            row[ "name" ]: row[ "id" ]
            for row in self._connection.execute( "SELECT id, name FROM object" )
        }
        tag_ids = {
            row[ "name" ]: row[ "id" ]
            for row in self._connection.execute( "SELECT id, name FROM tag" )
        }
        rows = [
            ( object_ids[ obj_name ], tag_ids[ tag_name ] )
            for obj_name, tag_name in links
            if obj_name in object_ids and tag_name in tag_ids
        ]
        self._connection.executemany(
            "INSERT OR IGNORE INTO object_tag ( object_id, tag_id ) VALUES ( ?, ? )",
            rows,
        )

    def add_rule(
        self,
        tag_name: str,
        operation_name: str,
        target_name: str,
        position: int | None = None,
    ) -> None:
        tag_id = self._id_of( "tag", tag_name )
        operation_id = self._id_of( "operation", operation_name, "id_operation" )
        target_id = self._id_of( "tag", target_name )
        if tag_id is None:
            raise   ValueError( f"tag not found: {tag_name}" )
        if operation_id is None:
            raise   ValueError( f"operation not found: {operation_name}" )
        if target_id is None:
            raise   ValueError( f"target tag not found: {target_name}" )
        if self._rule_exists( tag_id, operation_id, target_id ):
            return
        if position is None:
            position = self._next_position( tag_id )
        self._connection.execute(
            """
            INSERT INTO rule ( position, id_tag, id_operation, id_target )
            VALUES ( ?, ?, ?, ? )
            """,
            ( position, tag_id, operation_id, target_id ),
        )

    def create_engine( self ) -> TagEngine:
        direct_members: dict[ int, set[ int ] ] = { }
        for row in self._connection.execute( "SELECT tag_id, object_id FROM object_tag" ):
            direct_members.setdefault( row[ "tag_id" ], set( ) ).add( row[ "object_id" ] )

        rules_by_tag: dict[ int, list[ tuple[ str, int ] ] ] = { }
        rows = self._connection.execute(
            """
            SELECT rule.id_tag, operation.name AS operation, rule.id_target
            FROM rule
            JOIN operation ON operation.id_operation = rule.id_operation
            ORDER BY rule.position
            """
        )
        for row in rows:
            rules_by_tag.setdefault( row[ "id_tag" ], [ ] ).append(
                ( row[ "operation" ], row[ "id_target" ] )
            )

        all_object_ids = {
            row[ "id" ] for row in self._connection.execute( "SELECT id FROM object" )
        }
        return  TagEngine( direct_members, rules_by_tag, all_object_ids )

    def objects_of( self, tag_name: str ) -> list[ ObjectRecord ]:
        tag_id = self._id_of( "tag", tag_name )
        if tag_id is None:
            return  [ ]
        engine = self.create_engine( )
        member_ids = engine.members_of( tag_id )
        if not member_ids:
            return  [ ]
        placeholders = ",".join( "?" * len( member_ids ) )
        rows = self._connection.execute(
            f"SELECT name, original_name FROM object WHERE id IN ({placeholders}) ORDER BY name",
            list( member_ids ),
        )
        return  [
            ObjectRecord( name = row[ "name" ], original_name = row[ "original_name" ] )
            for row in rows
        ]

    def count_by_tag( self ) -> list[ TagCount ]:
        engine = self.create_engine( )
        rows = self._connection.execute( "SELECT id, name FROM tag" )
        counts = [
            TagCount(
                name = row[ "name" ],
                count = len( engine.members_of( row[ "id" ] ) ),
            )
            for row in rows
        ]
        return  sorted( counts, key = lambda item: item.count, reverse = True )

    def summary_by_kind( self ) -> list[ tuple[ str, int ] ]:
        rows = self._connection.execute(
            "SELECT kind, COUNT(*) AS cnt FROM symbol_meta GROUP BY kind ORDER BY cnt DESC"
        )
        return  [ ( row[ "kind" ], row[ "cnt" ] ) for row in rows ]

    def header_functions( self, header_name: str ) -> list[ dict[ str, str | None ] ]:
        rows = self._connection.execute(
            """
            SELECT o.name, o.original_name, m.deprecated, m.platform_gate,
                   s.return_type, s.receiver_handle, s.failure_return,
                   s.ownership_direction, s.callback_shape
            FROM symbol_meta m
            JOIN object o ON o.id = m.object_id
            LEFT JOIN function_signature s ON s.object_id = m.object_id
            WHERE m.header = ? AND m.kind = 'function'
            ORDER BY o.original_name
            """,
            ( header_name, ),
        )
        return  [ dict( row ) for row in rows ]

    def _rule_exists( self, tag_id: int, operation_id: int, target_id: int ) -> bool:
        row = self._connection.execute(
            "SELECT 1 FROM rule WHERE id_tag = ? AND id_operation = ? AND id_target = ?",
            ( tag_id, operation_id, target_id ),
        ).fetchone( )
        return  row is not None

    def _next_position( self, tag_id: int ) -> int:
        row = self._connection.execute(
            "SELECT COALESCE( MAX( position ), -1 ) + 1 AS next FROM rule WHERE id_tag = ?",
            ( tag_id, ),
        ).fetchone( )
        return  row[ "next" ]

    def _seed_operations( self ) -> None:
        self._connection.executemany(
            "INSERT OR IGNORE INTO operation ( name ) VALUES ( ? )",
            [ ( name, ) for name in OPERATION_NAMES ],
        )

    def _id_of( self, table: str, name: str, id_column: str = "id" ) -> int | None:
        row = self._connection.execute(
            f"SELECT {id_column} FROM {table} WHERE name = ?", ( name, )
        ).fetchone( )
        return  row[ id_column ] if row else None
