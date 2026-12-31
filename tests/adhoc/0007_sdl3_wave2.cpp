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
		println( "this executable is a battery of tests about: sdl3_wave2" );
		return	exit_success;
	}
	try
	{
		println( "starting tests for: sdl3_wave2" );

		//	--------------------------------------------------
		__using( ::sak::sdl3::
			,core
			,display
			,display_event
			,drop_event
			,event
			,event_action
			,event_type
			,events
			,hints
			,pixel_format
			,properties
			,surface
			,video
			,window
		)
		__using( ::std::, array, make_shared )

		//	version, metadata, main thread
		{
			const auto info = core::version( );
			ensure( info.major == 3, "expected sdl major version 3" );
			ensure( core::revision( ).size( ) > 0, "sdl revision must be non-empty" );
			ensure( core::is_main_thread( ), "test must run on main thread" );
			core::app_metadata( "sdl3_wave2", "1.0.0", "sak.sdl3.wave2" );
			ensure( core::app_metadata_property( core::metadata_name_key ) == "sdl3_wave2", "app metadata name mismatch" );
			bool ran = false;
			core::run_on_main_thread( [ & ]( ) { ran = true; }, true );
			ensure( ran, "run_on_main_thread did not execute callback" );
		}

		//	video drivers before init
		ensure( video::driver_count( ) > 0, "must have at least one video driver" );
		ensure( video::drivers( ).size( ) == static_cast< size_t >( video::driver_count( ) ), "driver count mismatch" );

		//	core + lifecycle watch + display + router + window + drop dispatch
		core app{ core::flag::video, core::flag::events };
		ensure( core::was_init( core::flag::video ), "video subsystem must be initialized" );
		ensure( core::was_init( core::flag::events ), "events subsystem must be initialized" );
		ensure( video::current_driver( ).has_value( ), "current video driver must be set" );
		( void )video::theme( );
		( void )video::screensaver_enabled( );

		//	display queries
		{
			const auto displays = display::all( );
			ensure( not displays.empty( ), "expected at least one display" );
			const auto primary = display::primary( );
			ensure( primary.valid( ), "primary display must be valid" );
			ensure( primary.properties( ).valid( ), "display properties must be valid" );
			const auto rect = primary.bounds( );
			const auto extent = rect.size( );
			ensure( display::geometry::width( extent ) > 0 and display::geometry::height( extent ) > 0, "display bounds must be positive" );
			ensure( primary.content_scale( ) > 0.0f, "display content scale must be positive" );
			( void )primary.usable_bounds( );
			( void )primary.current_orientation( );
			( void )primary.natural_orientation( );
			( void )primary.name( );
			ensure( primary.current_mode( ).has_value( ), "current display mode must exist" );
			ensure( primary.desktop_mode( ).has_value( ), "desktop display mode must exist" );
			( void )primary.fullscreen_modes( );
			( void )primary.closest_fullscreen_mode( { 640, 480 } );
			ensure( display::for_point( { 0, 0 } ).valid( ), "display for origin must be valid" );
			ensure( display::for_rect( rect ).valid( ), "display for bounds must be valid" );
		}

		//	window queries and properties construction
		struct test_listener final : core::listener, window::listener
		{
			bool	saw_low_memory{ false };
			bool	saw_locale{ false };
			bool	saw_theme{ false };
			bool	saw_display_added{ false };
			bool	saw_drop_fallback{ false };
			bool	saw_window_resize{ false };
			bool	saw_window_drop{ false };
			bool	saw_quit{ false };

			void low_memory( ) override { saw_low_memory = true; }
			void locale_changed( ) override { saw_locale = true; }
			void system_theme_changed( ) override { saw_theme = true; }
			void display_added( const display_event& ) override { saw_display_added = true; }
			void drop( const drop_event& ) override { saw_drop_fallback = true; }
			void resize( const window::geometry::size& ) override { saw_window_resize = true; }
			void drop_text( const drop_event& ) override { saw_window_drop = true; }
			void quit( ) override { saw_quit = true; }
		};

		auto observer = make_shared< test_listener >( );
		app.listeners( ) += observer;

		const auto custom_type = events::register_events( 1 );
		int routed_count = 0;
		app.add_router(
			static_cast< event_type >( custom_type )
			,static_cast< event_type >( custom_type )
			,[ & ]( const event& ) { ++routed_count; }
		);

		{
			properties creation;
			creation.text( SDL_PROP_WINDOW_CREATE_TITLE_STRING, "wave2" );
			creation.number( SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 320 );
			creation.number( SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 240 );
			creation.boolean( SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, true );
			creation.boolean( SDL_PROP_WINDOW_CREATE_RESIZABLE_BOOLEAN, true );

			window main_window( creation );
			ensure( main_window.valid( ), "window must be valid" );
			ensure( SDL_GetWindowID( main_window.id( ) ) not_eq 0, "window id must be non-zero" );
			ensure( main_window.title( ) == "wave2", "window title mismatch" );
			ensure( main_window.properties( ).valid( ), "window properties must be valid" );
			ensure( main_window.flags( ).any( { window::flag::hidden } ), "window should be hidden" );
			ensure( SDL_GetWindowFromID( SDL_GetWindowID( main_window.id( ) ) ) not_eq nullptr, "window lookup by id failed" );
			ensure( not window::all( ).empty( ), "window list must be non-empty" );
			ensure( main_window.pixel_density( ) > 0.0f, "pixel density must be positive" );
			ensure( main_window.display_scale( ) > 0.0f, "display scale must be positive" );
			ensure( main_window.pixel_format( ) not_eq pixel_format::unknown, "window pixel format must be known" );
			( void )main_window.safe_area( );
			( void )main_window.progress( );
			( void )main_window.progress_value( );
			( void )main_window.opacity( );
			( void )main_window.keyboard_grab( );
			( void )main_window.mouse_grab( );
			( void )main_window.mouse_rect( );
			( void )main_window.fullscreen_mode( );
			( void )main_window.parent( );
			main_window.minimum_size( { 100, 100 } );
			main_window.maximum_size( { 800, 600 } );
			ensure( main_window.minimum_size( ) == window::geometry::size{ 100, 100 }, "minimum size mismatch" );
			ensure( main_window.maximum_size( ) == window::geometry::size{ 800, 600 }, "maximum size mismatch" );
			main_window.listeners( ) += observer;

			surface icon( { 16, 16 }, pixel_format::rgba32 );
			main_window.icon( icon );

			//	move-safety check: move window into a new variable and ensure event dispatch still works
			window moved_window = ::std::move( main_window );
			ensure( moved_window.valid( ), "moved window must remain valid" );

			//	event queue & dispatch checks
			int watched_count = 0;
			{
				const auto watcher = events::watch_event( [ & ]( event& event_value ) -> bool
				{
					if( static_cast< uint32_t >( event_value.type( ) ) == custom_type )
						++watched_count;
					return	true;
				} );

				SDL_Event event{ };
				event.type = custom_type;
				ensure( SDL_PushEvent( &event ), "push custom event failed" );
				ensure( SDL_GetEventDescription( &event, nullptr, 0 ) > 0, "event description must be non-empty" );
				ensure( events::has( static_cast< event_type >( custom_type ) ), "queue must contain custom event" );

				event = { };
				event.type = SDL_EVENT_LOW_MEMORY;
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_LOCALE_CHANGED;
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_SYSTEM_THEME_CHANGED;
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_DISPLAY_ADDED;
				event.display.displayID = display::primary( ).id( );
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_WINDOW_RESIZED;
				event.window.windowID = SDL_GetWindowID( moved_window.id( ) );
				event.window.data1 = 400;
				event.window.data2 = 300;
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_DROP_TEXT;
				event.drop.windowID = SDL_GetWindowID( moved_window.id( ) );
				event.drop.data = "hello";
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_DROP_FILE;
				event.drop.windowID = 0;
				event.drop.data = "fallback.txt";
				SDL_PushEvent( &event );

				event = { };
				event.type = SDL_EVENT_QUIT;
				SDL_PushEvent( &event );
			}

			const bool still_running = app.poll( );
			ensure( not still_running, "poll must return false after quit event" );
			ensure( watched_count == 1, "event watcher must fire for custom event" );
			ensure( routed_count == 1, "core router must fire for custom event" );
			ensure( observer->saw_low_memory, "low_memory watch listener must fire" );
			ensure( observer->saw_locale, "locale_changed listener must fire" );
			ensure( observer->saw_theme, "system_theme_changed listener must fire" );
			ensure( observer->saw_display_added, "display_added listener must fire" );
			ensure( observer->saw_window_resize, "moved window resize listener must fire" );
			ensure( observer->saw_window_drop, "window drop_text listener must fire" );
			ensure( observer->saw_drop_fallback, "core drop fallback listener must fire" );
			ensure( observer->saw_quit, "quit listener must fire" );

			//	peep and flush
			SDL_Event peek_event{ };
			peek_event.type = custom_type;
			SDL_PushEvent( &peek_event );
			array< event, 2 > buffer{ };
			const auto custom_event_type = static_cast< event_type >( custom_type );
			ensure( events::peep( buffer, event_action::peek, custom_event_type, custom_event_type ) == 1, "peep must see 1 event" );
			events::flush( static_cast< event_type >( custom_type ) );
			ensure( not events::has( static_cast< event_type >( custom_type ) ), "flush must clear custom event" );
		}
		//	--------------------------------------------------

		println( "all tests for sdl3_wave2 passed" );
	}
	catch( const exception& error )
	{
		println( "test failed: {}", error.what( ) );
		return	exit_failure;
	}

	return	exit_success;
}


