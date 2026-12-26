//	
//	SPDX-FileCopyrightText: 2026 Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
//	SPDX-License-Identifier: GPL-3.0-or-later
//	


//	using	config/sdl3.json


#define GLAD_GL_IMPLEMENTATION


#include <game/fps.hpp>
#include <sak/application.hpp>
#include <sak/opengl/opengl.hpp>
#include <sak/sdl3/sdl3.hpp>


//	do not include error validations or comments without explicit user request

namespace demo {

	__using( ::std::
		,array
		,as_bytes
		,bind_back
		,make_shared
		,make_unique
		,map
		,pair
		,regex
		,shared_ptr
		,size_t
		,span
		,string_view
		,to_string
		,unique_ptr
		,vector
	)
	__using( ::std::regex_constants::, ECMAScript, multiline )
	__using( ::sak::, application, format )
	__using( ::sak::fso::, text_file )
	__using( ::sak::meta::, kind_of )
	__using( ::sak::opengl::, buffer, program, shader, vertex_array )
	__using( ::sak::ranges::, fold_left_first, index_of, lazy_transform, to )
	__using( ::sak::ranges::views::, enumerate, match_pair, regex_matches )
	__using( ::sak::sdl3::, core, window )
	__using( ::sak::string_tools::, placeholder )
	__using( ::std::ranges::, for_each )
	__using( ::std::views::, concat, filter, join, join_with, single, transform, values, zip_transform )
	__using_alias( ::sak::g3f::, color, position, velocity )
	__using_static( ::sak::g3f::, zero )
	using	direction		=	::sak::g3f::point;
	using	geometry		=	::sak::g2i;
	using	planar_point	=	::sak::g2f::point;
	using	namespace	::sak::math;


	//	demo-side interface for heterogeneous buffers assigned to storage binding slots
	struct bindable
	{
		virtual ~bindable( ) = default;
		virtual auto bind( const GLint index ) -> void = 0;
		virtual auto flush( ) const noexcept -> void = 0;
	};


	//	demo-side shader storage transport over the generic opengl buffer
	//	adds the flat payload header, upload, growth and slot rebinding owned by the demo layer
	template< typename t_payload >
	class storage_buffer final : public bindable
	{
	public:
		struct ssbo_header { GLuint m_count; GLuint m_stride; };

		explicit storage_buffer(
			 const size_t initial_count = 0uz
			,const size_t initial_capacity = 16uz
		)
			:m_data( initial_count )
			,m_capacity( max( initial_count, max( initial_capacity, 1uz ) ) )
		{
			m_data.reserve( m_capacity );
			allocate( m_capacity );
		}

		auto reserve( const size_t required_capacity ) -> void
		{
			if( required_capacity <= m_capacity )
				return;

			size_t new_capacity = m_capacity;
			while( new_capacity < required_capacity )
				new_capacity *= 2uz;

			m_data.reserve( new_capacity );
			allocate( new_capacity );
		}

		auto push_back( const t_payload& item ) -> void
		{
			reserve( m_data.size( ) + 1uz );
			m_data.push_back( item );
		}

		auto clear( ) noexcept -> void { m_data.clear( ); }

		auto flush( ) const noexcept -> void override
		{
			write_header( );
			if( not m_data.empty( ) )
				m_buffer->update( sizeof( ssbo_header ), as_bytes( span( m_data.data( ), m_data.size( ) ) ) );
		}

		auto operator[ ]( const size_t index ) -> t_payload& { return m_data[ index ]; }
		auto data( ) const noexcept -> const vector< t_payload >& { return m_data; }

		auto bind( const GLint index ) -> void override
		{
			m_slot = index;
			rebind( );
		}

	private:
		auto allocate( const size_t capacity ) -> void
		{
			m_capacity = capacity;
			m_buffer = make_unique< buffer >( sizeof( ssbo_header ) + capacity * sizeof( t_payload ), buffer::flag::dynamic_storage );
			write_header( );
			rebind( );
		}

		auto rebind( ) noexcept -> void
		{
			if( m_slot >= 0 )
				m_buffer->bind( buffer::target::shader_storage, static_cast< GLuint >( m_slot ) );
		}

		auto write_header( ) const noexcept -> void
		{
			const ssbo_header header{
				 static_cast< GLuint >( m_data.size( ) )
				,sizeof( t_payload ) / sizeof( float )
			};
			m_buffer->update( 0, as_bytes( span( &header, 1uz ) ) );
		}

		vector< t_payload >		m_data;
		size_t					m_capacity;
		unique_ptr< buffer >	m_buffer;
		GLint					m_slot{ -1 };
	};


	template< typename t_payload >
	using	ssbo	=	storage_buffer< t_payload >;


	class environment final : public window::listener
	{
	public:
		environment(
			 const color& background
			,const float ambient
			,const float volume
		)	:m_buffer( 1uz, 1uz )
		{ m_buffer[ 0 ] = { background, ambient, volume, { } }; }

		//	half of the screen size in pixels
		auto pixel_resize( const geometry::size& new_size ) -> void override
		{
			m_buffer[ 0 ].m_half_screen_size = planar_point{ new_size } / 2.0f;
			m_buffer.flush( );
		}

		auto storage( ) noexcept -> bindable& { return m_buffer; }

	private:
		//	scene-wide values, transferred as flat floats and assembled manually on the gpu
		struct payload
		{
			color	m_background;
			float	m_ambient;
			float	m_volume;
			planar_point	m_half_screen_size;
		};	//	total 8 floats

		ssbo< payload >	m_buffer;
	};


	class camera final : public window::listener
	{
	public:
		using	window::listener::move;

		camera( const float focal, const float speed, const float rotation_rate )
			:m_buffer( 1uz, 1uz )
			,m_focal( focal )
			,m_speed( speed )
			,m_rotation_rate( rotation_rate )
		{ }

		//	world frame from the eye, the sight direction and an up hint
		auto view( const position& eye, const direction& sight, const direction& up_hint ) noexcept -> void
		{
			auto& slot = m_buffer[ 0 ];
			const direction forward = normalize( sight ) | to;
			const direction right = normalize( cross( up_hint, forward ) ) | to;
			slot.m_position = eye;
			slot.m_orientation = { right, cross( forward, right ) | to, forward };
			update_pixel_vectors( );
		}

		//	world-space size of one pixel, derived from the screen and the projection
		auto pixel_resize( const geometry::size& new_size ) -> void override
		{
			m_pixel_scale = 2.0f / ( min( planar_point{ new_size } ) * m_focal );
			update_pixel_vectors( );
			m_buffer.flush( );
		}

		//	local movement expressed in the camera frame: right, up and forward
		auto move( const velocity& local, const float delta_seconds ) noexcept -> void
		{
			auto& slot = m_buffer[ 0 ];
			slot.m_position += *fold_left_first( zip_transform( multiplies, slot.m_orientation, local ) ,plus ) * ( m_speed * delta_seconds );
		}

		//	rotate the whole orientation basis around the given axis, keeping pitch, yaw and roll
		auto turn( const direction& rotation, const float delta_seconds ) noexcept -> void
		{
			auto& slot = m_buffer[ 0 ];
			slot.m_orientation = slot.m_orientation
				|	lazy_transform( bind_back( rotate, rotation, m_rotation_rate * delta_seconds ) )
				|	lazy_transform( to )
				|	to;
			update_pixel_vectors( );
		}

		auto storage( ) noexcept -> bindable& { return m_buffer; }

	private:
		//	world-space pixel vectors derived from the orientation basis and the pixel scale
		auto update_pixel_vectors( ) noexcept -> void { m_buffer[ 0 ].m_pixel_axes = m_buffer[ 0 ].m_orientation * m_pixel_scale; }

		//	position followed by the orientation basis and the pixel axes, both ordered as right, up and forward
		struct payload
		{
			position				m_position;
			array< direction, 3 >	m_orientation;
			array< direction, 3 >	m_pixel_axes;
		};	//	total 21 floats

		ssbo< payload >	m_buffer;
		const float	m_focal;
		const float	m_speed;
		const float	m_rotation_rate;
		float		m_pixel_scale{ 0.0f };
	};


	using	table	=	map< string, string >;

	inline constexpr string shader_directory{ "data/shader" };


	//	load every glsl document of one directory into a name-to-source table
	//	the file stem is the key and a directory cannot hold two files with the same stem and extension
	auto load_glsl_table( const string& base_path ) -> table
	{
		__using( ::std::filesystem::, directory_iterator )

		table documents = directory_iterator( base_path )
			|	filter( [ ]( const auto& entry ) { return entry.is_regular_file( ) and entry.path( ).extension( ) == ".glsl"; } )
			|	transform( [ ]( const auto& file_entry ) -> pair< string, string >
				{
					const text_file file( file_entry.path( ) );
					return	pair{ file.name( ), file.content( ) };
				} )
			|	to;

		return	documents;
	}


	//	the figure concept: split ssbo payloads, the runtime figure interface, loader of two-region glsl files and host storage
	struct figure
	{
		//	runtime figure interface: the name resolves the loaded type id and the parameters are the per-type tail
		class shape
		{
		public:
			virtual ~shape( ) = default;
			virtual auto name( ) const noexcept -> string_view = 0;
			virtual auto parameters( ) const -> vector< float > = 0;
		};

		//	glsl evaluators loaded from individual files, keyed by file stem with deterministic type ids
		class loader
		{
		public:
			struct entry { GLuint m_type_id; string m_declarations; string m_evaluator; };
			using	table	=	map< string, entry >;

			explicit loader( const ::demo::table& documents )
				:m_figures( load( documents ) )
			{ }

			auto figures( ) const noexcept -> const table& { return m_figures; }
			auto type_id( const string_view name ) const -> GLuint { return m_figures.at( string( name ) ).m_type_id; }

		private:
			static auto extract_regions( const string& source ) -> map< string, string >
			{
				map< string, string > regions;
				for( const auto& [ region_name, region_body ] : source
					|	regex_matches( regex( "^//\\t(\\w+)[\\r\\n]((?:[\\s\\S]*?[^\\r\\n])?)[\\r\\n]*^//\\t\\1", ECMAScript | multiline ) )
					|	match_pair )
					regions.emplace( region_name, region_body );
				return	regions;
			}

			static auto build_entry( const GLuint type_id, const string& source ) -> entry
			{
				auto regions = extract_regions( source );
				return	entry{ type_id, ::std::move( regions.at( "declarations" ) ), ::std::move( regions.at( "evaluator" ) ) };
			}

			//	build every glsl evaluator from one name-to-source table, keyed by file stem
			static auto load( const ::demo::table& documents ) -> table
			{
				return	documents | enumerate
					|	transform( [ ]( auto&& indexed_text )
						{
							auto&& [ index, text_entry ] = indexed_text;
							return	pair{
								 text_entry.first
								,build_entry( index, text_entry.second )
							};
						} )
					|	to;
			}

			table	m_figures;
		};

		//	split scene storage keeping entries and base in lockstep with per-type tail floats in the data arena
		class storage
		{
		public:
			explicit storage( const loader& figures_loader ) noexcept
				:m_loader( figures_loader )
			{ }

			auto write( const shape& item, const position& world_position, const color& tint ) -> void
			{
				const vector< float > parameters = item.parameters( );
				m_entries.reserve( m_entries.data( ).size( ) + 1uz );
				m_base.reserve( m_base.data( ).size( ) + 1uz );
				m_data.reserve( m_data.data( ).size( ) + parameters.size( ) );

				m_entries.push_back( { m_loader.type_id( item.name( ) ), static_cast< GLuint >( m_data.data( ).size( ) ) } );
				m_base.push_back( { world_position, tint } );
				for( const float value : parameters )
					m_data.push_back( { value } );
			}

			auto flush( ) const noexcept -> void
			{
				m_entries.flush( );
				m_base.flush( );
				m_data.flush( );
			}

			auto entries( ) noexcept -> bindable& { return m_entries; }
			auto base( ) noexcept -> bindable& { return m_base; }
			auto data( ) noexcept -> bindable& { return m_data; }

		private:
			struct entry { GLuint m_type_id; GLuint m_offset; };
			struct head { position m_position; color  m_color; };	//	total 7 floats
			struct tail { float m_value; };

			const loader&	m_loader;
			ssbo< entry >	m_entries;
			ssbo< head >	m_base;
			ssbo< tail >	m_data;
		};

		//	join one rendered section of blocks
		template< typename t_view >
		static auto restored_section(
			 const t_view& blocks
			,const string& separator
			,const string& prefix = { }
			,const string& suffix = { }
		) -> string
		{
			return	prefix
				+ string( blocks | join_with( string( separator ) ) | to )
				+ suffix;
		}

		//	one dispatch case constructing figure_item and inlining its evaluator block from the template
		static auto dispatch_case( const loader::table::value_type& source_entry, const string& dispatch_template ) -> string
		{
			const auto& [ name, item ] = source_entry;
			const map< string, string > values{
				 { "type-id", to_string( item.m_type_id ) }
				,{ "name", name }
				,{ "evaluator", item.m_evaluator }
			};
			return	placeholder( dispatch_template ).apply( values );
		}
	};


	//	cpu sphere defined by its radius
	class sphere final : public figure::shape
	{
	public:
		explicit sphere( const float radius ) noexcept
			:m_radius( radius )
		{ }

		auto name( ) const noexcept -> string_view override { return "sphere"; }
		auto parameters( ) const -> vector< float > override { return { m_radius }; }

	private:
		float	m_radius;
	};


	//	cpu triangle defined by three world vertices, deriving centroid, normal and gpu parameters
	class triangle final : public figure::shape
	{
	public:
		using	data	=	array< ::demo::position, 3 >;

		explicit triangle( const data& vertices ) noexcept
			:m_vertices( vertices )
		{ }

		auto name( ) const noexcept -> string_view override { return "triangle"; }

		auto position( ) const noexcept -> ::demo::position { return *fold_left_first( m_vertices, plus ) / 3; }
		auto position( const ::demo::position& value ) noexcept -> void
		{
			const ::demo::position offset = value - position( );
			for_each( m_vertices, [ & ]( ::demo::position& item ) { item += offset; } );
		}

		auto normal( ) const noexcept -> direction
		{ return normalize( cross( m_vertices[ 1 ] - m_vertices[ 0 ], m_vertices[ 2 ] - m_vertices[ 0 ] ) ) | to; }
		auto normal( const direction& value ) noexcept -> void
		{
			__using( ::std::numbers::, pi_v )
			const direction current = normal( );
			const direction target = normalize( value ) | to;
			const float cosine_angle = clamp( dot( current, target ), -1.0f, 1.0f );
			if( 1.0f - cosine_angle <= 1e-6f )
				return;
			const bool is_opposite = cosine_angle <= -1.0f + 1e-6f;
			const direction axis = is_opposite ? orthogonal_axis( current ) : normalize( cross( current, target ) ) | to;
			const float angle = is_opposite ? pi_v< float > : arccosine( cosine_angle );
			const ::demo::position center = position( );
			for_each( m_vertices, [ & ]( ::demo::position& item ) { item = ( center + rotate( item - center, axis, angle ) ) | to; } );
		}

		auto parameters( ) const -> vector< float > override
		{ return concat( m_vertices | lazy_transform( bind_back( minus, position( ) ) ), single( normal( ) ) ) | join | to; }

	private:
		static auto orthogonal_axis( const direction& unit ) noexcept -> direction
		{
			const auto magnitudes = unit | absolute;
			direction candidate{ };
			candidate[ *index_of( magnitudes, min( magnitudes ) ) ] = 1.0f;
			return	normalize( cross( unit, candidate ) ) | to;
		}

		data	m_vertices;
	};


	//	fragment template copy with every placeholder replaced by its generated content
	auto assemble_fragment(
		 const string& fragment_template
		,const figure::loader& loader
		,const string& storage_bindings
		,const string& dispatch_template
	) -> string
	{
		const string storage_name{ "storage-bindings" };
		const string declarations_name{ "figure-declarations" };
		const string dispatch_name{ "figure-dispatch" };
		const placeholder fragment( fragment_template );
		map< string, string > generated;
		generated.emplace( storage_name, figure::restored_section( single( storage_bindings ), "\n" ) );
		generated.emplace(
			 declarations_name
			,figure::restored_section( loader.figures( ) | values | transform( &figure::loader::entry::m_declarations ), "\n\n" )
		);
		generated.emplace(
			 dispatch_name
			,figure::restored_section(
				 loader.figures( ) | transform( bind_back( figure::dispatch_case, dispatch_template ) )
				,"\n"
				,"\t\tswitch( entry.type_id )\n\t\t{\n"
				,"\n\t\t}"
			)
		);
		return	fragment.apply( generated );
	}


	//	split a combined glsl document into its named sections
	auto split_sections( const string_view source ) -> map< string, string >
	{
		map< string, string > parsed_sections;
		for( const auto& [ name, body ] : source
			|	regex_matches( regex( "^//\\t(\\w+)-shader[\\r\\n]([\\s\\S]*?)^//\\t\\1-shader", ECMAScript | multiline ) )
			|	match_pair )
			parsed_sections.emplace( name, body );
		return	parsed_sections;
	}


	//	compile every named section into a shader of the kind its name declares
	auto compile_sections( const map< string, string >& sections_by_name ) -> map< shader::type, shader >
	{
		map< shader::type, shader > shaders;
		for( const auto& [ name, body ] : sections_by_name )
		{
			const shader::type kind = kind_of< shader::type >( name );
			shaders.try_emplace( kind, body, kind );
		}
		return	shaders;
	}


	//	every glsl section compiled in memory with figure evaluators from the figure loader
	auto compile_shaders(
		 const figure::loader& loader
		,const string& storage_bindings
	) -> map< shader::type, shader >
	{
		const text_file template_file( shader_directory + "/figures.glsl" );
		const text_file dispatch_file( shader_directory + "/dispatch-case.glsl" );
		const string fragment_name( "fragment" );
		auto sections = split_sections( template_file.content( ) );
		sections.at( fragment_name ) = assemble_fragment( sections.at( fragment_name ), loader, storage_bindings, dispatch_file.content( ) );
		return	compile_sections( sections );
	}


	class demo final : public application
	{
	public:
		using	enum	window::flag;

		demo( const int argument_count, const char* argument_values[ ] )
			: application( argument_count, argument_values
				,"this executable renders figures through the agnostic pipeline;\n"
				 "w and s move forward and back, a and d turn left and right\n"
				 "shift with a or d strafes, shift with w or s moves up or down\n"
				 "f11 toggles fullscreen and q or escape quits"
			)
			,m_core( )
			,m_window( "glsl figures", { opengl, resizable } )
			,m_context( m_window )
			,m_environment( make_shared< environment >( color{ 0.0f, 0.0f, 0.0f, 1.0f }, 0.3f, 0.7f ) )
			,m_camera( make_shared< camera >( 2.0f, 1.5f, 1.5f ) )
			,m_loader( load_glsl_table( shader_directory + "/figures" ) )
			,m_figures( m_loader )
			,m_vertex_array( )
			,m_shaders( compile_shaders( m_loader, binding_lines( ) ) )
			,m_shader_program( m_shaders | values )
			,m_window_handler( make_shared< window_handler >( *this ) )
		{
			m_vertex_array.bind( );
			m_shader_program.use( );

			m_camera->view( { 0.0f, 0.0f, -2.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f } );

			m_figures.write( sphere{ 0.40f }, { -1.00f, 0.0f, 1.0f }, { 0.0f, 1.0f, 1.0f, 1.0f } );
			m_figures.write( sphere{ 0.40f }, {  1.00f, 0.0f, 1.0f }, { 1.0f, 0.0f, 1.0f, 1.0f } );
			triangle blue_triangle{ triangle::data{
				 position{ -0.45f, -0.40f, 0.0f }
				,position{  0.45f, -0.40f, 0.0f }
				,position{  0.00f,  0.50f, 0.0f }
			} };
			blue_triangle.position( { 0.00f, 0.0f, 1.0f } );
			blue_triangle.normal( { 0.35f, 0.25f, -1.0f } );
			m_figures.write( blue_triangle, blue_triangle.position( ), { 1.0f, 1.0f, 0.0f, 1.0f } );

			m_environment->storage( ).flush( );
			m_camera->storage( ).flush( );
			m_figures.flush( );
			assign_slots( );

			const auto screen_size = m_window.pixel_size( );
			m_environment->pixel_resize( screen_size );
			m_camera->pixel_resize( screen_size );
		}

		auto run( ) -> void override
		{
			__using( ::std::chrono::, duration, high_resolution_clock )
			m_window.listeners( ) += m_window_handler;
			m_window.listeners( ) += m_environment;
			m_window.listeners( ) += m_camera;

			m_frame_limiter.compute( );
			auto last_time = high_resolution_clock::now( );

			m_core.run( [ & ]( )
			{
				const auto current_time = high_resolution_clock::now( );
				update( duration< float >( current_time - last_time ).count( ) );
				last_time = current_time;

				gl_draw_arrays( GL_TRIANGLE_STRIP, 0, 4 );

				m_window.swap( );
				m_frame_limiter.compute( );
			} );
		}

	private:
		__using_alias( ::game::, fps )
		__using_alias( ::sak::sdl3::opengl::, context )

		//	one axis of a vector and the value a key writes into it
		struct axis_effect
		{
			size_t	m_axis;
			float	m_value;
		};

		//	physical key, the shift state that selects it and the axis effect it drives
		struct key_binding
		{
			SDL_Keycode	m_key;
			bool		m_shifted;
			axis_effect	m_effect;
		};

		struct storage_slot
		{
			string	m_block_name;
			string	m_ssbo_name;
			string	m_element_type;
			bindable*	m_binding;
		};

		//	axes of the local movement ordered as right, up and forward
		static constexpr size_t m_right_axis{ 0 };
		static constexpr size_t m_up_axis{ 1 };
		static constexpr size_t m_forward_axis{ 2 };

		//	axis of the rotation around the vertical direction
		static constexpr size_t m_yaw_axis{ 1 };

		//	key bindings written only into the velocity vector
		static constexpr array< key_binding, 6 > m_velocity_bindings{ {
			 { SDLK_W, false, { m_forward_axis,  1.0f } }
			,{ SDLK_S, false, { m_forward_axis, -1.0f } }
			,{ SDLK_W, true,  { m_up_axis,       1.0f } }
			,{ SDLK_S, true,  { m_up_axis,      -1.0f } }
			,{ SDLK_A, true,  { m_right_axis,   -1.0f } }
			,{ SDLK_D, true,  { m_right_axis,    1.0f } }
		} };

		//	key bindings written only into the rotation vector
		static constexpr array< key_binding, 2 > m_rotation_bindings{ {
			 { SDLK_A, false, { m_yaw_axis, -1.0f } }
			,{ SDLK_D, false, { m_yaw_axis,  1.0f } }
		} };

		//	window events forwarded to the demo that owns the handler
		class window_handler final : public window::listener
		{
		public:
			explicit window_handler( demo& owner ) noexcept
				:m_owner( owner )
			{ }

			void key_down( const SDL_KeyboardEvent& event ) override;
			void key_up( const SDL_KeyboardEvent& event ) override;
			void focus_lost( ) override;

		private:
			demo&	m_owner;
		};

		core						m_core;
		window						m_window;
		context						m_context;
		shared_ptr< environment >	m_environment;
		shared_ptr< camera >		m_camera;
		figure::loader				m_loader;
		figure::storage				m_figures;

		array< storage_slot, 5 > m_storage_slots{ {
			 { "environment_buffer"		,"environment_ssbo"		,"float"	,&m_environment->storage( ) }
			,{ "camera_buffer"			,"camera_ssbo"			,"float"	,&m_camera->storage( ) }
			,{ "figure_entry_buffer"	,"figure_entry_ssbo"	,"uint"		,&m_figures.entries( ) }
			,{ "figure_base_buffer"		,"figure_base_ssbo"		,"float"	,&m_figures.base( ) }
			,{ "figure_data_buffer"		,"figure_data_ssbo"		,"float"	,&m_figures.data( ) }
		} };

		vertex_array	m_vertex_array;
		map< shader::type, shader >	m_shaders;
		program	m_shader_program;
		fps		m_frame_limiter{ 60 };
		//	movement and rotation state, each driven by its own key bindings
		velocity	m_velocity{ };
		direction	m_rotation{ };
		shared_ptr< window_handler >	m_window_handler;

		auto indexed_slots( ) const noexcept { return m_storage_slots | enumerate; }

		//	render every storage binding line from its position and slot description
		auto binding_lines( ) const -> string
		{
			return	indexed_slots( )
				|	transform( [ ]( const auto& indexed_slot )
					{
						const auto& [ index, slot ] = indexed_slot;
						return	format(
							 "layout( std430, binding = {} ) readonly buffer {} {{ uint count; uint stride; {} data[]; }} {};"
							,index
							,slot.m_block_name
							,slot.m_element_type
							,slot.m_ssbo_name
						);
					} )
				|	join_with( string( "\n" ) )
				|	to;
		}

		auto assign_slots( ) -> void
		{
			for( const auto& [ index, slot ] : indexed_slots( ) )
				slot.m_binding->bind( index );
		}

		//	write the axis effect of every binding the key activates, or clear every axis it drives
		template< size_t t_count >
		static auto write(
			 direction& target
			,const array< key_binding, t_count >& bindings
			,const SDL_Keycode key
			,const bool shifted
			,const bool pressed
		) -> void
		{
			for( const auto& binding : bindings )
				if( binding.m_key == key and ( binding.m_shifted == shifted or not pressed ) )
					target[ binding.m_effect.m_axis ] = pressed ? binding.m_effect.m_value : 0.0f;
		}

		//	press or release the axis effects of both vectors for one key event
		auto apply( const SDL_Keycode key, const bool shifted, const bool pressed ) -> void
		{
			write( m_velocity, m_velocity_bindings, key, shifted, pressed );
			write( m_rotation, m_rotation_bindings, key, shifted, pressed );
		}

		auto update( const float delta_seconds ) -> void
		{
			if( m_velocity == zero and m_rotation == zero )
				return;
			if( m_velocity not_eq zero )
				m_camera->move( m_velocity, delta_seconds );
			if( m_rotation not_eq zero )
				m_camera->turn( m_rotation, delta_seconds );
			m_camera->storage( ).flush( );
		}
	};


	auto demo::window_handler::key_down( const SDL_KeyboardEvent& event ) -> void
	{
		if( event.key == SDLK_ESCAPE or event.key == SDLK_Q )
			m_owner.m_core.quit( );
		else if( event.key == SDLK_F11 and not event.repeat )
			m_owner.m_window.toggle_fullscreen( );
		else
			m_owner.apply( event.key, ( event.mod bitand SDL_KMOD_SHIFT ) not_eq 0, true );
	}

	//	releasing a key clears every axis it drives regardless of the shift state
	auto demo::window_handler::key_up( const SDL_KeyboardEvent& event ) -> void { m_owner.apply( event.key, false, false ); }

	auto demo::window_handler::focus_lost( ) -> void
	{
		m_owner.m_velocity = { };
		m_owner.m_rotation = { };
	}


} 


auto main( const int argument_count, const char* argument_values[ ] ) -> int
{
	__using( ::std::, println )
	__using( ::sak::, application )
	__using( ::demo::, demo )

	try
	{
		println( "starting agnostic pipeline example" );

		demo app( argument_count, argument_values );
		app.run( );

		println( "agnostic pipeline finished successfully" );
	}
	catch( const application::help_requested& ) { return exit_success; }
	catch( const runtime_error& error )
	{
		println( "test failed: {}", error.what( ) );
		return	exit_failure;
	}

	return	exit_success;
}


