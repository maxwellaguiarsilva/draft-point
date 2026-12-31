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
#   File:   docs/agent/analyses/sdl3/sdl3-tag/src/sdl3_tag/models.py
#   Author: Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
#
#   Created on 2026-12-31
#


from typing import NamedTuple


class Rule( NamedTuple ):
    """rule item applying an operation over a target tag (order in array defines fold position)"""
    operation: str
    target: str


class TagCount( NamedTuple ):
    """tag name and the number of objects belonging to it"""
    name: str
    count: int


class ObjectRecord( NamedTuple ):
    """object name and optional original source name"""
    name: str
    original_name: str | None = None


class ParameterInfo( NamedTuple ):
    """single parsed C parameter"""
    type_name: str
    name: str
    is_pointer: bool
    is_const: bool


class ExtractedSymbol( NamedTuple ):
    """parsed SDL3 symbol with documentation and optional signature facts"""
    name: str
    original_name: str
    kind: str
    header: str
    category: str | None
    since: str | None
    deprecated: str | None
    threadsafety: str | None
    platform_gate: str | None
    return_type: str | None = None
    params: tuple[ ParameterInfo, ... ] = ( )
    receiver_handle: str | None = None
    out_params: tuple[ str, ... ] = ( )
    ptr_len_pairs: tuple[ tuple[ str, str ], ... ] = ( )
    callback_pair: tuple[ str, str ] | None = None
    callback_shape: str | None = None
    failure_return: str | None = None
    ownership_direction: str | None = None
    ownership_role: str | None = None
    domain_name: str | None = None
    is_flag_set: bool = False
