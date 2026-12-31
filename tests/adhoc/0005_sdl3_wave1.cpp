//	
//	SPDX-FileCopyrightText: 2026 Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
//	SPDX-License-Identifier: GPL-3.0-or-later
//	


//	using	config/sdl3.json


#include <sak/sdl3/sdl3.hpp>


auto main( const int argument_count, const char* argument_values[ ] ) -> int
{
	__using( ::std::, vector, println, exception )
	__using( ::sak::ranges::, contains )

	const vector< string > arguments( argument_values, argument_values + argument_count );

	if( contains( arguments, { "-h", "--help" } ) )
	{
		println( "this executable is a battery of tests about: sdl3_wave1" );
		return	exit_success;
	}
	try
	{
		println( "starting tests for: sdl3_wave1" );

		//	--------------------------------------------------
		__using( ::sak::, byte )
		__using( ::sak::sdl3::
			,blend_factor
			,blend_mode
			,blend_modes
			,blend_operation
			,color
			,colorspace
			,hints
			,palette
			,pixel_format
			,pixels
			,properties
			,scale_mode
			,surface
		)
		__using( ::std::, array, span )

		//	properties
		{
			properties group;
			ensure( group.valid( ), "properties group must be valid" );
			group.text( "name", "wave1" );
			group.number( "count", 42 );
			group.floating( "ratio", 0.5f );
			group.boolean( "enabled", true );
			ensure( group.has( "name" ), "property name must exist" );
			ensure( group.kind( "name" ) == properties::type::text, "property kind mismatch" );
			ensure( group.text_or( "name", "" ) == "wave1", "property text mismatch" );
			ensure( group.number( "count" ) == 42, "property number mismatch" );
			ensure( group.floating( "ratio" ) == 0.5f, "property float mismatch" );
			ensure( group.boolean( "enabled" ), "property bool mismatch" );
			{
				const auto guard = group.lock( );
				int enumerated = 0;
				group.enumerate( [ & ]( const string& ) { ++enumerated; } );
				ensure( enumerated == 4, "expected 4 enumerated properties" );
			}
			properties copy_group;
			group.copy_to( copy_group );
			ensure( copy_group.number( "count" ) == 42, "copied property mismatch" );
			group.clear( "count" );
			ensure( not group.has( "count" ), "cleared property should not exist" );
			int payload = 0;
			group.pointer( "opaque", properties::pointer_value{ &payload } );
			ensure( group.pointer( "opaque" ) == properties::pointer_value{ &payload }, "pointer property mismatch" );
			int cleaned = 0;
			{
				properties cleanup_group;
				int owned_value = 0;
				cleanup_group.pointer_with_cleanup(
					"owned"
					,properties::pointer_value{ &owned_value }
					,[ & ]( properties::pointer_value ) { ++cleaned; }
				);
				ensure( cleanup_group.pointer( "owned" ).valid( ), "cleanup pointer must be set" );
			}
			ensure( cleaned == 1, "pointer cleanup must run on group destruction" );
		}

		//	hints
		{
			int notifications = 0;
			{
				const auto watcher = hints::watch( "SAK_SDL3_TEST_HINT", [ & ]( const string&, auto, auto ) { ++notifications; } );
				hints::set_number( "SAK_SDL3_TEST_HINT", 7 );
				ensure( hints::get_number( "SAK_SDL3_TEST_HINT", 0 ) == 7, "hint number mismatch" );
				hints::set_boolean( "SAK_SDL3_TEST_HINT", true );
				ensure( hints::get_boolean( "SAK_SDL3_TEST_HINT", false ), "hint bool mismatch" );
				hints::reset( "SAK_SDL3_TEST_HINT" );
				ensure( not hints::get( "SAK_SDL3_TEST_HINT" ).has_value( ), "reset hint should be empty" );
			}
			ensure( notifications >= 2, "hint watcher must receive notifications" );
		}

		//	blend_modes
		{
			const auto custom = blend_modes::compose(
				blend_factor::source_alpha
				,blend_factor::one_minus_source_alpha
				,blend_operation::add
				,blend_factor::one
				,blend_factor::one_minus_source_alpha
				,blend_operation::add
			);
			ensure( custom not_eq blend_mode::invalid, "custom blend mode must be valid" );
		}

		//	pixels and palette
		{
			ensure( pixels::format_name( pixel_format::rgba32 ).size( ) > 0, "format name must be non-empty" );
			const auto masks = pixels::masks( pixel_format::rgba32 );
			ensure( masks.bits_per_pixel == 32, "rgba32 must be 32 bpp" );
			ensure( pixels::format_for( masks ) == pixel_format::rgba32, "format roundtrip mismatch" );
			const auto details = pixels::details( pixel_format::rgba32 );
			ensure( details.has_value( ), "pixel format details must exist" );
			const auto mapped = pixels::map_rgba( *details, color{ 10, 20, 30, 40 } );
			const auto decoded = pixels::read_rgba( mapped, *details );
			ensure( decoded.red == 10 and decoded.green == 20 and decoded.blue == 30 and decoded.alpha == 40, "rgba roundtrip mismatch" );
			palette entries( 2 );
			const array< color, 2 > table{ color{ 255, 0, 0, 255 }, color{ 0, 255, 0, 255 } };
			entries.colors( table );
			ensure( entries.count( ) == 2, "palette count mismatch" );
			const auto colors = entries.colors( );
			ensure( colors.size( ) == 2 and colors[ 0 ].red == 255 and colors[ 1 ].green == 255, "palette colors mismatch" );
		}

		//	surface
		{
			surface source( { 16, 16 }, pixel_format::rgba32 );
			ensure( source.valid( ), "surface must be valid" );
			ensure( source.format( ) == pixel_format::rgba32, "surface format mismatch" );
			source.colorspace( colorspace::srgb );
			source.blend( blend_mode::blend );
			ensure( source.blend( ) == blend_mode::blend, "surface blend mismatch" );
			source.clear( { 0.0f, 0.0f, 0.0f, 1.0f } );
			source.write_pixel( { 2, 3 }, color{ 100, 150, 200, 255 } );
			const auto px = source.read_pixel( { 2, 3 } );
			ensure( px.red == 100 and px.green == 150 and px.blue == 200 and px.alpha == 255, "surface pixel mismatch" );
			{
				const auto lock = source.lock( );
				ensure( lock.pixels( ).size( ) >= 16 * 16 * 4, "locked pixel span too small" );
			}
			surface destination( { 32, 32 }, pixel_format::rgba32 );
			source.blit_scaled( destination, scale_mode::nearest );
			const auto scaled = source.scale( { 8, 8 }, scale_mode::linear );
			ensure( scaled.valid( ), "scaled surface must be valid" );
			vector< byte > dst_bytes( 16 * 16 * 4 );
			surface::convert_pixels(
				{ 16, 16 }
				,pixel_format::rgba32
				,span< const byte >{ source.data( ).data( ), source.data( ).size( ) }
				,source.pitch( )
				,pixel_format::argb32
				,dst_bytes
				,16 * 4
			);
			const auto props = source.properties( );
			ensure( props.valid( ), "surface properties must be valid" );
		}
		//	--------------------------------------------------

		println( "all tests for sdl3_wave1 passed" );
	}
	catch( const exception& error )
	{
		println( "test failed: {}", error.what( ) );
		return	exit_failure;
	}

	return	exit_success;
}


