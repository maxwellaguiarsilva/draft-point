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
		println( "this executable is a battery of tests about: sdl3_wave3" );
		return	exit_success;
	}
	try
	{
		println( "starting tests for: sdl3_wave3" );

		//	--------------------------------------------------
		__using( ::sak::, byte )
		__using( ::sak::sdl3::
			,blend_mode
			,color
			,core
			,event_type
			,events
			,floating_color
			,logical_presentation_mode
			,pixel_format
			,render_event
			,renderer
			,scale_mode
			,surface
			,texture
			,texture_access
			,texture_address_mode
			,vertex
			,window
		)
		__using( ::std::, array, make_shared, span )

		//	render driver discovery before video init
		ensure( renderer::driver_count( ) > 0, "must have at least one render driver" );
		ensure( renderer::drivers( ).size( ) == static_cast< size_t >( renderer::driver_count( ) ), "render driver count mismatch" );

		core app{ core::flag::video, core::flag::events };

		//	software renderer over surface
		surface canvas{ { 64, 64 }, pixel_format::rgba8888 };
		renderer software{ canvas };
		ensure( software.valid( ), "software renderer must be valid" );
		ensure( software.name( ) == renderer::software_driver_name, "expected software renderer name" );
		ensure( software.properties( ).valid( ), "renderer properties must be valid" );
		ensure( software.output_size( ) == ::sak::g2i::size{ 64, 64 }, "output size mismatch" );
		ensure( software.current_output_size( ) == ::sak::g2i::size{ 64, 64 }, "current output size mismatch" );
		( void )software.safe_area( );

		//	draw state roundtrip
		software.draw_color( color{ 12, 34, 56, 255 } );
		const auto read_color = software.draw_color( );
		ensure( read_color.red == 12 and read_color.green == 34 and read_color.blue == 56 and read_color.alpha == 255, "draw color mismatch" );

		software.draw_color_float( floating_color{ 0.25f, 0.5f, 0.75f, 1.0f } );
		const auto read_float_color = software.draw_color_float( );
		ensure( read_float_color.red > 0.2f and read_float_color.alpha > 0.9f, "draw float color mismatch" );

		software.color_scale( 1.0f );
		ensure( software.color_scale( ) == 1.0f, "color scale mismatch" );

		software.draw_blend( blend_mode::blend );
		ensure( software.draw_blend( ) == blend_mode::blend, "draw blend mode mismatch" );

		software.default_texture_scale_mode( scale_mode::nearest );
		ensure( software.default_texture_scale_mode( ) == scale_mode::nearest, "default texture scale mode mismatch" );

		software.address_mode( { texture_address_mode::clamp, texture_address_mode::wrap } );
		const auto address_modes = software.address_mode( );
		ensure( address_modes.horizontal == texture_address_mode::clamp and address_modes.vertical == texture_address_mode::wrap, "texture address mode mismatch" );

		//	clear and primitive draws + pixel readback
		software.draw_color( color{ 20, 40, 60, 255 } );
		software.clear( );
		software.draw_color( color{ 200, 100, 50, 255 } );
		software.fill_rect( ::sak::g2f::rectangle{ { 4.0f, 4.0f }, { 20.0f, 20.0f } } );
		software.draw_point( { 32.0f, 32.0f } );
		const array< ::sak::g2f::position, 2 > segment{ ::sak::g2f::position{ 0.0f, 0.0f }, ::sak::g2f::position{ 10.0f, 10.0f } };
		software.draw_lines( segment );
		software.draw_points( segment );
		software.draw_line( { 1.0f, 1.0f }, { 5.0f, 5.0f } );
		software.draw_rect( ::sak::g2f::rectangle{ { 24.0f, 24.0f }, { 40.0f, 40.0f } } );
		software.debug_text( { 2.0f, 50.0f }, "wave3" );
		software.debug_text_format( { 2.0f, 40.0f }, "%d", 3 );
		software.present( );

		const auto snapshot = software.read_pixels( );
		ensure( snapshot.valid( ), "read_pixels must return a valid surface" );
		const auto inside_pixel = snapshot.read_pixel( { 10, 10 } );
		ensure( inside_pixel.red == 200 and inside_pixel.green == 100 and inside_pixel.blue == 50, "filled rect pixel mismatch" );

		//	viewport, clip, scale, logical presentation
		software.viewport( ::sak::g2i::rectangle{ { 0, 0 }, { 32, 32 } } );
		ensure( software.viewport_set( ), "viewport should be set" );
		software.viewport( { } );
		ensure( not software.viewport_set( ), "viewport should be cleared" );

		software.clip_rect( ::sak::g2i::rectangle{ { 2, 2 }, { 16, 16 } } );
		ensure( software.clip_enabled( ), "clip rect should be enabled" );
		software.clip_rect( { } );
		ensure( not software.clip_enabled( ), "clip rect should be disabled" );

		software.scale( { 2.0f, 2.0f } );
		ensure( software.scale( ) == ::sak::g2f::size{ 2.0f, 2.0f }, "render scale mismatch" );
		software.scale( { 1.0f, 1.0f } );

		software.logical_presentation( { 32, 32 }, logical_presentation_mode::letterbox );
		const auto presentation = software.logical_presentation( );
		ensure( presentation.size == ::sak::g2i::size{ 32, 32 } and presentation.mode == logical_presentation_mode::letterbox, "logical presentation mismatch" );
		( void )software.logical_presentation_rect( );
		const auto mapped_render = software.coordinates_from_window( { 16.0f, 16.0f } );
		const auto mapped_window = software.coordinates_to_window( mapped_render );
		ensure( mapped_window[ 0 ] > 10.0f and mapped_window[ 1 ] > 10.0f, "coordinate conversion roundtrip mismatch" );
		software.logical_presentation( { 0, 0 }, logical_presentation_mode::disabled );

		//	streaming texture, update, lock guards, properties, draw variants
		auto streaming = software.create_texture( pixel_format::rgba8888, texture_access::streaming, { 8, 8 } );
		ensure( streaming.valid( ), "streaming texture must be valid" );
		ensure( streaming.size( ) == ::sak::g2f::size{ 8.0f, 8.0f }, "texture size mismatch" );
		ensure( streaming.properties( ).valid( ), "texture properties must be valid" );
		ensure( renderer::from_texture( streaming ).has_value( ), "from_texture must return renderer" );

		streaming.color_mod( color{ 255, 128, 64, 255 } );
		const auto tex_color = streaming.color_mod( );
		ensure( tex_color.red == 255 and tex_color.green == 128 and tex_color.blue == 64, "texture color_mod mismatch" );
		streaming.alpha_mod( 180 );
		ensure( streaming.alpha_mod( ) == 180, "texture alpha_mod mismatch" );
		streaming.alpha_mod_float( 0.5f );
		ensure( streaming.alpha_mod_float( ) > 0.4f and streaming.alpha_mod_float( ) < 0.6f, "texture alpha_mod_float mismatch" );
		streaming.blend( blend_mode::blend );
		ensure( streaming.blend( ) == blend_mode::blend, "texture blend mode mismatch" );
		streaming.scale( scale_mode::nearest );
		ensure( streaming.scale( ) == scale_mode::nearest, "texture scale mode mismatch" );

		vector< byte > upload( 8 * 8 * 4, byte{ 255 } );
		streaming.update( { }, span< const byte >{ upload }, 8 * 4 );

		{
			auto guard = streaming.lock( );
			ensure( guard.pitch( ) >= 8 * 4, "texture lock pitch too small" );
			ensure( not guard.pixels( ).empty( ), "texture lock pixels must not be empty" );
			guard.pixels( )[ 0 ] = 128;
		}
		{
			auto surface_guard = streaming.lock_surface( );
			ensure( surface_guard.target( ).valid( ), "locked texture surface must be valid" );
		}

		software.draw_texture( streaming, { }, ::sak::g2f::rectangle{ { 0.0f, 0.0f }, { 8.0f, 8.0f } } );
		software.draw_texture_rotated( streaming, { }, ::sak::g2f::rectangle{ { 8.0f, 0.0f }, { 16.0f, 8.0f } }, 45.0 );
		software.draw_texture_tiled( streaming, { }, 1.0f, ::sak::g2f::rectangle{ { 16.0f, 0.0f }, { 32.0f, 16.0f } } );
		software.draw_texture_9grid( streaming, { }, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, ::sak::g2f::rectangle{ { 0.0f, 16.0f }, { 16.0f, 32.0f } } );
		software.draw_texture_9grid_tiled( streaming, { }, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, ::sak::g2f::rectangle{ { 16.0f, 16.0f }, { 32.0f, 32.0f } }, 1.0f );

		const array< vertex, 3 > triangle{
			 vertex{ { 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } }
			,vertex{ { 16.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 1.0f }, { 1.0f, 0.0f } }
			,vertex{ { 0.0f, 16.0f }, { 0.0f, 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f } }
		};
		const array< int, 3 > indices{ 0, 1, 2 };
		software.draw_geometry( nullptr, triangle, indices );

		//	texture from surface and render target
		auto from_surf = software.create_texture( snapshot );
		ensure( from_surf.valid( ), "texture from surface must be valid" );
		auto render_target = software.create_texture( pixel_format::rgba8888, texture_access::target, { 16, 16 } );
		software.target( &render_target );
		ensure( software.target( ).has_value( ), "render target must be active" );
		software.clear( );
		software.target( nullptr );
		ensure( not software.target( ).has_value( ), "render target must be cleared" );
		software.flush( );

		//	render event routing on core and window listeners
		struct core_render_listener final : core::listener
		{
			int	targets_reset_count{ 0 };
			int	device_reset_count{ 0 };
			int	device_lost_count{ 0 };

			void render_targets_reset( const render_event& ) override { ++targets_reset_count; }
			void render_device_reset( const render_event& ) override { ++device_reset_count; }
			void render_device_lost( const render_event& ) override { ++device_lost_count; }
		};

		auto core_observer = make_shared< core_render_listener >( );
		app.listeners( ) += core_observer;

		SDL_Event event{ };
		event.type = SDL_EVENT_RENDER_TARGETS_RESET;
		event.render.windowID = 0;
		SDL_PushEvent( &event );
		event.type = SDL_EVENT_RENDER_DEVICE_RESET;
		SDL_PushEvent( &event );
		event.type = SDL_EVENT_RENDER_DEVICE_LOST;
		SDL_PushEvent( &event );
		app.poll( );

		ensure( core_observer->targets_reset_count == 1, "core render_targets_reset not dispatched" );
		ensure( core_observer->device_reset_count == 1, "core render_device_reset not dispatched" );
		ensure( core_observer->device_lost_count == 1, "core render_device_lost not dispatched" );

		//	window-scoped render event routing via create_window_and_renderer
		auto pair = renderer::create_window_and_renderer( "sdl3_wave3", { 64, 64 }, { window::flag::hidden } );
		ensure( pair.window.valid( ) and pair.context.valid( ), "create_window_and_renderer failed" );
		ensure( renderer::from_window( pair.window ).has_value( ), "from_window must return renderer" );

		struct window_render_listener final : window::listener
		{
			int	targets_reset_count{ 0 };
			void render_targets_reset( const render_event& payload ) override
			{
				if( payload.type == event_type::render_targets_reset )
					++targets_reset_count;
			}
		};

		auto window_observer = make_shared< window_render_listener >( );
		pair.window.listeners( ) += window_observer;

		SDL_Event window_render_event{ };
		window_render_event.type = SDL_EVENT_RENDER_TARGETS_RESET;
		window_render_event.render.windowID = SDL_GetWindowID( pair.window.id( ) );
		SDL_PushEvent( &window_render_event );
		app.poll( );
		ensure( window_observer->targets_reset_count == 1, "window render_targets_reset not dispatched" );
		//	--------------------------------------------------

		println( "all tests for sdl3_wave3 passed" );
	}
	catch( const exception& error )
	{
		println( "test failed: {}", error.what( ) );
		return	exit_failure;
	}

	return	exit_success;
}


