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
#   File:   docs/agent/analyses/sdl3/sdl3-tag/src/sdl3_tag/extract.py
#   Author: Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
#
#   Created on 2026-12-31
#


import re
from pathlib import Path

from .models import ExtractedSymbol, ParameterInfo

_RE_CAMEL_1 = re.compile( r"([A-Z]+)([A-Z][a-z])" )
_RE_CAMEL_2 = re.compile( r"([a-z0-9])([A-Z])" )
_RE_CATEGORY = re.compile( r"#\s*Category([A-Za-z0-9_]+)" )
_RE_DOC_COMMENT = re.compile( r"/\*\*(.*?)\*/", re.DOTALL )
_RE_SINCE = re.compile( r"\\since\s+([^\n*]+)" )
_RE_DEPRECATED = re.compile( r"\\deprecated\s+([^\n*]+)" )
_RE_THREADSAFETY = re.compile( r"\\threadsafety\s+([^\n*]+)" )
_RE_FUNC = re.compile(
    r"extern\s+SDL_DECLSPEC\s+([^;]+?)(?:\s+|(?<=\*))SDLCALL\s+(SDL_[A-Za-z0-9_]+)\s*\(([^;]*?)\)\s*;",
    re.DOTALL,
)
_RE_DEFINE = re.compile( r"^\s*#\s*define\s+(SDL_[A-Za-z0-9_]+)(?:\([^)]*\))?(?:\s+|$)", re.MULTILINE )
_RE_ENUM = re.compile(
    r"typedef\s+enum\s+(SDL_[A-Za-z0-9_]+)?\s*\{([^}]*)\}\s*(SDL_[A-Za-z0-9_]+)\s*;",
    re.DOTALL,
)
_RE_ENUMERATOR = re.compile( r"\b(SDL_[A-Za-z0-9_]+)\s*(?:=|,|$)" )
_RE_CALLBACK = re.compile(
    r"typedef\s+([^;(]+?)\(\s*SDLCALL\s*\*\s*(SDL_[A-Za-z0-9_]+)\s*\)\s*\(([^;]*?)\)\s*;",
    re.DOTALL,
)
_RE_OPAQUE = re.compile( r"typedef\s+(?:struct|union)\s+(SDL_[A-Za-z0-9_]+)\s+(SDL_[A-Za-z0-9_]+)\s*;" )
_RE_STRUCT_UNION = re.compile(
    r"typedef\s+(struct|union)\s+(SDL_[A-Za-z0-9_]+)?\s*\{.*?\}\s*(SDL_[A-Za-z0-9_]+)\s*;",
    re.DOTALL,
)
_RE_ALIAS_TYPEDEF = re.compile(
    r"typedef\s+(?!struct\b|union\b|enum\b)([^;()]+?)\s+(SDL_[A-Za-z0-9_]+)\s*;"
)
_RE_PREPROC_IF = re.compile( r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$" )
_RE_SCOPE_ROW = re.compile( r"^\|\s*`(SDL[A-Za-z0-9_]*\.h)`\s*\|\s*([^|]+)\|\s*([^|]+)\|" )
_RE_PLATFORM_TOKEN = re.compile(
    r"\b(SDL_PLATFORM_[A-Z0-9_]+|__WIN32__|__ANDROID__|__IOS__|__LINUX__|__APPLE__|__EMSCRIPTEN__|_WIN32)\b"
)

_LEN_SUFFIXES = ( "len", "length", "size", "count", "num", "bytes", "max", "maxlen" )
_SKIP_DEFINES_SUFFIX = ( "_h_", "_H_" )


def to_snake( name: str ) -> str:
    stripped = name.removeprefix( "SDL_" )
    step1 = _RE_CAMEL_1.sub( r"\1_\2", stripped )
    step2 = _RE_CAMEL_2.sub( r"\1_\2", step1 )
    return  step2.lower( )


def to_kebab( name: str ) -> str:
    return  to_snake( name ).replace( "_", "-" )


def parse_scope_doc( scope_path: Path ) -> dict[ str, tuple[ list[ str ], str ] ]:
    """return header -> (subjects, classification) from docs/agent/analyses/sdl3/scope.md"""
    mapping: dict[ str, tuple[ list[ str ], str ] ] = { }
    if not scope_path.exists( ):
        return  mapping
    for line in scope_path.read_text( encoding = "utf-8" ).splitlines( ):
        match = _RE_SCOPE_ROW.match( line.strip( ) )
        if not match:
            continue
        header = match.group( 1 ).strip( )
        raw_subjects = match.group( 2 ).strip( )
        classification = match.group( 3 ).strip( ).lower( ).replace( " ", "-" )
        subjects = re.findall( r"`([^`]+)`", raw_subjects )
        if not subjects and raw_subjects.lower( ) not in ( "none", "umbrella", "external header", "boundary" ):
            subjects = [ raw_subjects.lower( ).replace( " ", "-" ) ]
        mapping[ header ] = ( subjects, classification )
    return  mapping


def _extract_doc_before( text: str, offset: int ) -> tuple[ str | None, str | None, str | None ]:
    window_start = max( 0, offset - 4000 )
    prefix = text[ window_start:offset ]
    if ";" in prefix.splitlines( )[ -1 ] if prefix else False:
        return  ( None, None, None )
    matches = list( _RE_DOC_COMMENT.finditer( prefix ) )
    if not matches:
        return  ( None, None, None )
    last = matches[ -1 ]
    tail = prefix[ last.end( ): ]
    if ";" in tail or "}" in tail or "#define" in tail:
        return  ( None, None, None )
    body = last.group( 1 )
    since_m = _RE_SINCE.search( body )
    dep_m = _RE_DEPRECATED.search( body )
    ts_m = _RE_THREADSAFETY.search( body )
    return (
        since_m.group( 1 ).strip( ) if since_m else None,
        dep_m.group( 1 ).strip( ) if dep_m else None,
        ts_m.group( 1 ).strip( ) if ts_m else None,
    )


def _line_platform_gates( text: str ) -> list[ str | None ]:
    lines = text.splitlines( )
    stack: list[ str | None ] = [ ]
    gates: list[ str | None ] = [ ]
    for line in lines:
        m = _RE_PREPROC_IF.match( line )
        if m:
            directive, expr = m.group( 1 ), m.group( 2 ).strip( )
            if directive in ( "if", "ifdef", "ifndef" ):
                tokens = sorted( set( _RE_PLATFORM_TOKEN.findall( expr ) ) )
                stack.append( ",".join( tokens ) if tokens else None )
            elif directive == "elif":
                if stack:
                    stack.pop( )
                tokens = sorted( set( _RE_PLATFORM_TOKEN.findall( expr ) ) )
                stack.append( ",".join( tokens ) if tokens else None )
            elif directive == "else":
                if stack:
                    prev = stack.pop( )
                    stack.append( f"not({prev})" if prev else None )
            elif directive == "endif":
                if stack:
                    stack.pop( )
        active = [ g for g in stack if g ]
        gates.append( " & ".join( active ) if active else None )
    return  gates


def _offset_to_gate( text: str, gates: list[ str | None ], offset: int ) -> str | None:
    line_idx = text.count( "\n", 0, offset )
    if 0 <= line_idx < len( gates ):
        return  gates[ line_idx ]
    return  None


def _parse_params( raw_params: str ) -> tuple[ ParameterInfo, ... ]:
    cleaned = " ".join( raw_params.replace( "\n", " " ).split( ) ).strip( )
    if not cleaned or cleaned == "void":
        return  ( )
    parts = [ p.strip( ) for p in cleaned.split( "," ) if p.strip( ) ]
    result: list[ ParameterInfo ] = [ ]
    for part in parts:
        if part == "...":
            result.append( ParameterInfo( "...", "...", False, False ) )
            continue
        is_const = "const" in part.split( )
        is_pointer = "*" in part
        name_match = re.search( r"([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])?\s*$", part )
        param_name = name_match.group( 1 ) if name_match else ""
        type_part = part[ :name_match.start( ) ].strip( ) if name_match else part
        type_part = re.sub( r"\s+", " ", type_part ).strip( )
        result.append( ParameterInfo( type_part, param_name, is_pointer, is_const ) )
    return  tuple( result )


def _analyze_function(
    name: str,
    return_type: str,
    params: tuple[ ParameterInfo, ... ],
) -> dict[ str, object ]:
    snake = to_snake( name )
    ret_clean = " ".join( return_type.split( ) )

    receiver_handle = None
    if params:
        first_type = params[ 0 ].type_name.replace( "const", "" ).replace( "*", "" ).strip( )
        if first_type.startswith( "SDL_" ) and (
            params[ 0 ].is_pointer or first_type.endswith( "ID" )
        ):
            if first_type not in ( "SDL_Rect", "SDL_FRect", "SDL_Point", "SDL_FPoint", "SDL_Color", "SDL_FColor", "SDL_Event" ):
                receiver_handle = to_kebab( first_type )

    out_params: list[ str ] = [ ]
    for p in params:
        if p.is_pointer and not p.is_const:
            low = p.name.lower( )
            if any( tok in low for tok in ( "out", "count", "result", "buttonid", "bounds", "state", "width", "height", "pitch", "pixels", "len", "size" ) ):
                out_params.append( p.name )
            elif p.type_name.count( "*" ) >= 2:
                out_params.append( p.name )

    ptr_len_pairs: list[ tuple[ str, str ] ] = [ ]
    for idx in range( len( params ) - 1 ):
        curr, nxt = params[ idx ], params[ idx + 1 ]
        if curr.is_pointer and not nxt.is_pointer:
            nxt_low = nxt.name.lower( )
            if any( nxt_low.endswith( s ) or nxt_low == s for s in _LEN_SUFFIXES ):
                ptr_len_pairs.append( ( curr.name, nxt.name ) )

    callback_pair = None
    callback_shape = None
    for idx, p in enumerate( params ):
        if "Callback" in p.type_name or "Function" in p.type_name or "Filter" in p.type_name or "Watch" in p.type_name:
            userdata = params[ idx + 1 ].name if idx + 1 < len( params ) and params[ idx + 1 ].is_pointer else ""
            callback_pair = ( p.name, userdata )
            if "Watch" in p.type_name or "Filter" in p.type_name or snake.startswith( "add_" ) or snake.startswith( "set_" ):
                callback_shape = "listener"
            else:
                callback_shape = "one-shot"
            break
    if callback_shape is None and "async_io_queue" in snake or "async_io_result" in snake:
        callback_shape = "queue-based"

    failure_return = None
    if ret_clean == "bool":
        failure_return = "bool"
    elif ret_clean.endswith( "*" ):
        failure_return = "null"
    elif ret_clean in ( "int", "Sint64", "Sint32" ):
        failure_return = "negative"
    elif ret_clean.endswith( "ID" ):
        failure_return = "zero-id"

    ownership_direction = "none"
    if any( snake.startswith( prefix ) for prefix in ( "create_", "open_", "load_", "alloc_", "acquire_", "begin_" ) ):
        ownership_direction = "acquire"
    elif any( snake.startswith( prefix ) for prefix in ( "destroy_", "close_", "free_", "release_", "end_", "submit_" ) ):
        ownership_direction = "release"
    elif receiver_handle is not None:
        ownership_direction = "borrow"

    return {
        "receiver_handle": receiver_handle,
        "out_params": tuple( out_params ),
        "ptr_len_pairs": tuple( ptr_len_pairs ),
        "callback_pair": callback_pair,
        "callback_shape": callback_shape,
        "failure_return": failure_return,
        "ownership_direction": ownership_direction,
    }


def extract_header( header_path: Path ) -> list[ ExtractedSymbol ]:
    text = header_path.read_text( encoding = "utf-8", errors = "replace" )
    header = header_path.name
    cat_match = _RE_CATEGORY.search( text )
    category = to_kebab( cat_match.group( 1 ) ) if cat_match else None
    gates = _line_platform_gates( text )

    symbols: list[ ExtractedSymbol ] = [ ]
    seen_keys: set[ tuple[ str, str ] ] = set( )

    def add( sym: ExtractedSymbol ) -> None:
        key = ( sym.kind, sym.name )
        if key in seen_keys:
            return
        seen_keys.add( key )
        symbols.append( sym )

    #   functions
    for m in _RE_FUNC.finditer( text ):
        ret_type = " ".join( m.group( 1 ).split( ) )
        orig_name = m.group( 2 )
        params = _parse_params( m.group( 3 ) )
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        analysis = _analyze_function( orig_name, ret_type, params )
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = "function",
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                return_type = ret_type,
                params = params,
                receiver_handle = analysis[ "receiver_handle" ],
                out_params = analysis[ "out_params" ],
                ptr_len_pairs = analysis[ "ptr_len_pairs" ],
                callback_pair = analysis[ "callback_pair" ],
                callback_shape = analysis[ "callback_shape" ],
                failure_return = analysis[ "failure_return" ],
                ownership_direction = analysis[ "ownership_direction" ],
                ownership_role = "none",
            )
        )

    #   callbacks
    callback_names: set[ str ] = set( )
    for m in _RE_CALLBACK.finditer( text ):
        orig_name = m.group( 2 )
        callback_names.add( orig_name )
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = "callback",
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                callback_shape = "listener" if "Watch" in orig_name or "Filter" in orig_name else "callback",
                ownership_role = "value",
            )
        )

    #   enums and enumerators
    enum_names: set[ str ] = set( )
    for m in _RE_ENUM.finditer( text ):
        orig_name = m.group( 3 )
        enum_names.add( orig_name )
        body = m.group( 2 )
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        domain = to_kebab( orig_name )
        is_flag = "flags" in domain or "mode" in domain
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = "enum",
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                domain_name = domain,
                is_flag_set = is_flag,
                ownership_role = "value",
            )
        )
        for line in body.splitlines( ):
            clean_line = re.sub( r"/\*.*?\*/", "", line ).split( "//" )[ 0 ].strip( )
            em = _RE_ENUMERATOR.match( clean_line )
            if em:
                en_name = em.group( 1 )
                add(
                    ExtractedSymbol(
                        name = en_name,
                        original_name = en_name,
                        kind = "enumerator",
                        header = header,
                        category = category,
                        since = since,
                        deprecated = dep,
                        threadsafety = ts,
                        platform_gate = gate,
                        domain_name = domain,
                        is_flag_set = is_flag,
                        ownership_role = "value",
                    )
                )

    #   structs and unions
    struct_names: set[ str ] = set( )
    for m in _RE_STRUCT_UNION.finditer( text ):
        kind = m.group( 1 )
        orig_name = m.group( 3 )
        struct_names.add( orig_name )
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = kind,
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                ownership_role = "value",
            )
        )

    #   opaque handles
    for m in _RE_OPAQUE.finditer( text ):
        orig_name = m.group( 2 )
        if orig_name in struct_names:
            continue
        struct_names.add( orig_name )
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = "opaque_handle",
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                ownership_role = "owner",
            )
        )

    #   alias typedefs (flags, IDs, primitives)
    for m in _RE_ALIAS_TYPEDEF.finditer( text ):
        orig_name = m.group( 2 )
        if orig_name in struct_names or orig_name in enum_names or orig_name in callback_names:
            continue
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        is_flag = orig_name.endswith( "Flags" ) or orig_name.endswith( "Mode" )
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = "typedef",
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                domain_name = to_kebab( orig_name ) if is_flag else None,
                is_flag_set = is_flag,
                ownership_role = "value",
            )
        )

    #   constants / macros
    for m in _RE_DEFINE.finditer( text ):
        orig_name = m.group( 1 )
        if orig_name.endswith( _SKIP_DEFINES_SUFFIX ):
            continue
        since, dep, ts = _extract_doc_before( text, m.start( ) )
        gate = _offset_to_gate( text, gates, m.start( ) )
        add(
            ExtractedSymbol(
                name = orig_name,
                original_name = orig_name,
                kind = "constant",
                header = header,
                category = category,
                since = since,
                deprecated = dep,
                threadsafety = ts,
                platform_gate = gate,
                ownership_role = "value",
            )
        )

    return  symbols


def extract_all( include_dir: Path ) -> list[ ExtractedSymbol ]:
    symbols: list[ ExtractedSymbol ] = [ ]
    for header_path in sorted( include_dir.glob( "SDL*.h" ) ):
        symbols.extend( extract_header( header_path ) )
    return  symbols
