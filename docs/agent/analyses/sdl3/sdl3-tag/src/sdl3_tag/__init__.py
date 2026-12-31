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
#   File:   docs/agent/analyses/sdl3/sdl3-tag/src/sdl3_tag/__init__.py
#   Author: Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
#
#   Created on 2026-12-31
#


import argparse
from pathlib import Path

from .db import tag_database
from .pipeline import run

_DEFAULT_INCLUDE_DIR = Path( "/usr/include/SDL3" )
_DEFAULT_SCOPE_DOC = Path( __file__ ).resolve( ).parents[ 3 ] / "scope.md"
_DEFAULT_DB = Path( __file__ ).resolve( ).parents[ 2 ] / "sdl3_tag.db"


def main( ) -> None:
    parser = argparse.ArgumentParser(
        description = "register SDL3 public API symbols into the tag database"
    )
    parser.add_argument(
        "--include-dir",
        type = Path,
        default = _DEFAULT_INCLUDE_DIR,
        help = f"SDL3 headers directory (default: {_DEFAULT_INCLUDE_DIR})",
    )
    parser.add_argument(
        "--scope-doc",
        type = Path,
        default = _DEFAULT_SCOPE_DOC,
        help = f"SDL3 scope markdown path (default: {_DEFAULT_SCOPE_DOC})",
    )
    parser.add_argument(
        "--db",
        type = Path,
        default = _DEFAULT_DB,
        help = f"sqlite database path (default: {_DEFAULT_DB})",
    )
    parser.add_argument(
        "--reset",
        action = "store_true",
        help = "recreate the database from scratch before registering",
    )
    parser.add_argument(
        "--count-by-tag",
        action = "store_true",
        help = "print the number of objects per tag and exit",
    )
    parser.add_argument(
        "--tag",
        type = str,
        help = "list all objects belonging to a tag and exit",
    )
    parser.add_argument(
        "--summary",
        action = "store_true",
        help = "print symbol counts grouped by kind and exit",
    )
    parser.add_argument(
        "--header-functions",
        type = str,
        help = "print parsed function signatures for a header (e.g. SDL_properties.h)",
    )
    args = parser.parse_args( )

    if args.tag:
        with tag_database( args.db ) as db:
            for obj in db.objects_of( args.tag ):
                print( obj.name )
        return

    if args.count_by_tag:
        with tag_database( args.db ) as db:
            for item in db.count_by_tag( ):
                print( f"{item.name}\t{item.count}" )
        return

    if args.summary:
        with tag_database( args.db ) as db:
            for kind, cnt in db.summary_by_kind( ):
                print( f"{kind}\t{cnt}" )
        return

    if args.header_functions:
        with tag_database( args.db ) as db:
            for row in db.header_functions( args.header_functions ):
                print(
                    f"{row[ 'original_name' ]}\tret={row[ 'return_type' ]}\t"
                    f"recv={row[ 'receiver_handle' ]}\town={row[ 'ownership_direction' ]}\t"
                    f"fail={row[ 'failure_return' ]}\tcb={row[ 'callback_shape' ]}"
                )
        return

    count = run( args.include_dir, args.scope_doc, args.db, reset = args.reset )
    print( f"registered {count} SDL3 symbols into {args.db}" )
