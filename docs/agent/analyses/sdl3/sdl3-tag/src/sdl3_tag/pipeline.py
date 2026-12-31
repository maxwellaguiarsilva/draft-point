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
#   File:   docs/agent/analyses/sdl3/sdl3-tag/src/sdl3_tag/pipeline.py
#   Author: Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
#
#   Created on 2026-12-31
#


from pathlib import Path

from .db import tag_database
from .extract import extract_all, parse_scope_doc
from .models import ObjectRecord


def run(
    include_dir: Path,
    scope_doc: Path,
    db_path: Path,
    reset: bool = False,
) -> int:
    if reset and db_path.exists( ):
        db_path.unlink( )

    scope_map = parse_scope_doc( scope_doc )
    symbols = extract_all( include_dir )

    #   prioritize non-excluded headers and function/type kinds over macro constants
    kind_rank = {
        "function": 0,
        "callback": 1,
        "enum": 2,
        "struct": 3,
        "union": 4,
        "opaque_handle": 5,
        "typedef": 6,
        "enumerator": 7,
        "constant": 8,
    }
    symbols.sort( key = lambda sym: ( 1 if sym.header == "SDL_oldnames.h" else 0, kind_rank.get( sym.kind, 9 ) ) )

    objects: list[ ObjectRecord ] = [ ]
    seen_names: set[ str ] = set( )
    tags: set[ str ] = set( )
    links: list[ tuple[ str, str ] ] = [ ]
    kind_tags: set[ str ] = set( )
    header_tags: set[ str ] = set( )
    subject_tags: set[ str ] = set( )
    receiver_tags: set[ str ] = set( )

    for sym in symbols:
        if sym.name not in seen_names:
            seen_names.add( sym.name )
            objects.append( ObjectRecord( name = sym.name, original_name = sym.original_name ) )

        kind_tag = f"kind-{sym.kind.replace( '_', '-' )}"
        header_tag = f"header-{sym.header.removesuffix( '.h' ).lower( ).replace( '_', '-' )}"
        tags.add( kind_tag )
        tags.add( header_tag )
        kind_tags.add( kind_tag )
        header_tags.add( header_tag )
        links.append( ( sym.name, kind_tag ) )
        links.append( ( sym.name, header_tag ) )

        if sym.category:
            cat_tag = f"category-{sym.category}"
            tags.add( cat_tag )
            links.append( ( sym.name, cat_tag ) )

        if sym.header in scope_map:
            subjects, classification = scope_map[ sym.header ]
            scope_tag = f"scope-{classification}"
            tags.add( scope_tag )
            links.append( ( sym.name, scope_tag ) )
            for subj in subjects:
                subj_tag = f"subject-{subj.lower( ).replace( '_', '-' ).replace( '::', '-' )}"
                tags.add( subj_tag )
                subject_tags.add( subj_tag )
                links.append( ( sym.name, subj_tag ) )

        if sym.receiver_handle:
            rec_tag = f"receiver-{sym.receiver_handle}"
            tags.add( rec_tag )
            receiver_tags.add( rec_tag )
            links.append( ( sym.name, rec_tag ) )

        if sym.domain_name:
            dom_tag = f"domain-{sym.domain_name}"
            tags.add( dom_tag )
            links.append( ( sym.name, dom_tag ) )
            if sym.is_flag_set:
                flag_tag = f"flag-{sym.domain_name}"
                tags.add( flag_tag )
                links.append( ( sym.name, flag_tag ) )

        if sym.callback_shape:
            cb_tag = f"callback-{sym.callback_shape}"
            tags.add( cb_tag )
            links.append( ( sym.name, cb_tag ) )

        if sym.ownership_direction and sym.ownership_direction != "none":
            own_tag = f"ownership-{sym.ownership_direction}"
            tags.add( own_tag )
            links.append( ( sym.name, own_tag ) )

        if sym.ownership_role and sym.ownership_role != "none":
            role_tag = f"role-{sym.ownership_role}"
            tags.add( role_tag )
            links.append( ( sym.name, role_tag ) )

        if sym.deprecated:
            tags.add( "deprecated" )
            links.append( ( sym.name, "deprecated" ) )

        if sym.platform_gate:
            tags.add( "platform-gated" )
            links.append( ( sym.name, "platform-gated" ) )

    #   derived root tags
    derived_roots = ( "kind", "header", "subject", "receiver", "in-scope-functions" )
    tags.update( derived_roots )

    with tag_database( db_path ) as db:
        db.add_objects( objects )
        db.add_tags( sorted( tags ) )
        db.link_many( links )
        db.add_symbols_metadata( symbols )

        for t in sorted( kind_tags ):
            db.add_rule( "kind", "union", t )
        for t in sorted( header_tags ):
            db.add_rule( "header", "union", t )
        for t in sorted( subject_tags ):
            db.add_rule( "subject", "union", t )
        for t in sorted( receiver_tags ):
            db.add_rule( "receiver", "union", t )
        if "kind-function" in tags and "scope-in-scope" in tags:
            db.add_rule( "in-scope-functions", "intersection", "kind-function" )
            db.add_rule( "in-scope-functions", "intersection", "scope-in-scope" )

    return  len( objects )
