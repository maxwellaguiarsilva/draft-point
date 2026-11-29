//	
//	SPDX-FileCopyrightText: 2026 Maxwell Aguiar Silva <maxwellaguiarsilva@gmail.com>
//	SPDX-License-Identifier: GPL-3.0-or-later
//	


//	using	config/sdl3.json


#define GLAD_GL_IMPLEMENTATION


#include <sak/fso/text_file.hpp>
#include <sak/opengl/program.hpp>
#include <sak/opengl/vertex_array.hpp>
#include <sak/ranges/fold_left_first.hpp>
#include <sak/ranges/views/enumerate.hpp>
#include <sak/sdl3/application.hpp>
#include <sak/sdl3/opengl/context.hpp>
#include <game/fps.hpp>


namespace demo {

	__using( ::std::
		,apply
		,array
		,bind_back
		,convertible_to
		,make_shared
		,map
		,pair
		,regex
		,remove_cvref_t
		,shared_ptr
		,size_t
		,string_view
		,to_string
		,tuple
	)
	__using( ::std::regex_constants::, ECMAScript, multiline )
	__using( ::sak::fso::, text_file )
	__using( ::sak::math::
		,absolute
		,arccosine
		,clamp
		,cross
		,dot
		,min
		,minus
		,multiplies
		,normalize
		,plus
		,rotate
	)
	__using( ::sak::opengl::, program, shader, vertex_array )
	__using( ::sak::ranges::
		,contains
		,fold_left_first
		,index_of
		,lazy_transform
		,to
	)
	__using( ::sak::ranges::views::, enumerate, match_pair, regex_matches )
	__using( ::sak::sdl3::, application, window )
	__using( ::sak::string_tools::, placeholder )
	__using( ::std::ranges::, count, find )
	__using( ::std::views::
		,concat
		,filter
		,join
		,join_with
		,single
		,transform
		,values
		,zip_transform
	)
	__using_alias( ::sak::g3f::, color, position, velocity )
	__using_static( ::sak::g3f::, zero )
	using	direction		=	::sak::g3f::point;
	using	planar_point	=	::sak::g2f::point;


	class environment
	{
	public:
		environment(
			 const color& background
			,const float ambient
			,const float volume
		)	:m_buffer( 1uz, 1uz )
		{ m_buffer[ 0 ] = { background, ambient, volume, { } }; }

		//	half of the screen size in pixels
		auto screen_size( const planar_point& value ) noexcept -> void { m_buffer[ 0 ].m_half_screen_size = value / 2.0f; }

		auto flush( ) const noexcept -> void { m_buffer.flush( ); }
		auto buffer_id( ) const noexcept -> GLuint { return m_buffer.id( ); }

	private:
		//	scene-wide values, transferred as flat floats and assembled manually on the gpu
		struct payload
		{
			color	m_background;
			float	m_ambient;
			float	m_volume;
			planar_point	m_half_screen_size;
		};	//	total 8 floats

		using	ssbo	=	shader::storage_buffer< payload >;
		ssbo	m_buffer;
	};


	class camera
	{
	public:
		camera( const float focal, const float speed )
			:m_buffer( 1uz, 1uz )
			,m_focal( focal )
			,m_speed( speed )
		{ }

		//	world frame from the eye, the sight direction and an up hint
		auto view( const position& eye, const direction& sight, const direction& up_hint ) noexcept -> void
		{
			auto& slot = m_buffer[ 0 ];
			slot.m_position = eye;
			slot.m_forward = normalize( sight ) | to;
			slot.m_right = normalize( cross( up_hint, slot.m_forward ) ) | to;
			slot.m_up = cross( slot.m_forward, slot.m_right ) | to;
			update_pixel_vectors( );
		}

		//	world-space size of one pixel, derived from the screen and the projection
		auto viewport( const planar_point& screen_size ) noexcept -> void
		{
			m_pixel_scale = 2.0f / ( min( screen_size ) * m_focal );
			update_pixel_vectors( );
		}

		//	local movement expressed in the camera frame: right, forward and up
		auto move( const velocity& local, const float delta_seconds ) noexcept -> void
		{
			auto& slot = m_buffer[ 0 ];
			slot.m_position += *fold_left_first(
				 zip_transform( multiplies, array{ slot.m_right, slot.m_forward, slot.m_up }, local )
				,plus
			) * ( m_speed * delta_seconds );
		}

		auto flush( ) const noexcept -> void { m_buffer.flush( ); }
		auto buffer_id( ) const noexcept -> GLuint { return m_buffer.id( ); }

	private:
		//	world-space pixel vectors derived from the orientation basis and the pixel scale
		auto update_pixel_vectors( ) noexcept -> void
		{
			auto& slot = m_buffer[ 0 ];
			slot.m_pixel_right = slot.m_right * m_pixel_scale;
			slot.m_pixel_up = slot.m_up * m_pixel_scale;
		}

		//	term deduplication that would alter this flat layout is held back
		//	the naming rule applies only where it does not break the architecture
		//	orientation basis plus the world-space contribution of one pixel of screen offset
		struct payload
		{
			position	m_position;
			direction	m_forward;
			direction	m_right;
			direction	m_up;
			direction	m_pixel_right;
			direction	m_pixel_up;
		};	//	total 18 floats

		using	ssbo	=	shader::storage_buffer< payload >;
		ssbo	m_buffer;
		const float	m_focal;
		const float	m_speed;
		float		m_pixel_scale{ 0.0f };
	};


	inline constexpr string_view shader_directory{ "data/shader" };


	//	compile-time constraint requiring a figure trait to declare its parameter count
	template< typename t_type >
	concept is_figure_trait = requires
	{
		{ t_type::m_parameter_count } -> convertible_to< size_t >;
	};


	//	file predicate selecting the glsl evaluator files of a figure directory
	inline constexpr auto is_glsl_file = [ ]( const auto& file_entry )
	{
		return	file_entry.is_regular_file( ) and file_entry.path( ).extension( ) == ".glsl";
	};

	//	file stem paired with its text content
	inline constexpr auto read_stem_text = [ ]( const auto& file_entry ) -> pair< string, string >
	{
		const text_file file( file_entry.path( ) );
		ensure( file.exists( ), "unable to read figure file: " + file_entry.path( ).string( ) );
		return	pair{ file.name( ), file.content( ) };
	};


	//	identifier of a figure trait read from its reflection token instead of a repeated string literal
	template< typename t_type >
	consteval auto evaluator_identifier( ) noexcept -> string_view
	{
		__using( ::std::meta::, identifier_of )
		return	identifier_of( ^^t_type );
	}


	//	close an injected region by mapping the next line back onto the template
	auto restored_diagnostics( const string& content, const size_t marker_line ) -> string
	{
		return	content + "\n#line " + to_string( marker_line + 1uz );
	}


	//	the figure concept: split ssbo payloads, compile-time traits, loader of two-region glsl files and host storage
	struct figure
	{
		struct payload
		{
			struct entry
			{
				GLuint	m_type_id;
				GLuint	m_offset;
			};

			struct base
			{
				position	m_position;
				color		m_color;
			};	//	total 7 floats

			struct data
			{
				float	m_value;
			};
		};

		//	compile-time descriptor carrying only the parameter count, its name is its identifier
		struct trait
		{
			struct sphere { static constexpr size_t m_parameter_count = 1uz; };
			struct triangle { static constexpr size_t m_parameter_count = 12uz; };
		};

		//	every registered trait, each one named by its own identifier
		static constexpr tuple traits{ trait::sphere{ }, trait::triangle{ } };

		//	apply one per-trait mapping across the whole registered set
		template< typename t_mapping >
		static constexpr auto map_traits( const t_mapping& mapping ) { return apply( mapping, traits ); }

		//	glsl evaluators loaded from individual files, keyed by file stem with deterministic type ids
		class loader
		{
		public:
			struct entry
			{
				GLuint	m_type_id;
				string	m_declarations;
				string	m_evaluator;
			};
			using	table	=	map< string, entry >;

			explicit loader( const string& base_path = string( shader_directory ) + "/figures" )
				:m_figures( load( base_path ) )
			{ }

			auto operator[ ]( const string_view name ) const -> const entry&
			{
				const string evaluator_name( name );
				ensure( contains( m_figures, evaluator_name ), "unknown figure evaluator: " + evaluator_name );
				return	m_figures.at( evaluator_name );
			}

			auto figures( ) const noexcept -> const table& { return m_figures; }

		private:
			static auto extract_regions( const string& name, const string& source ) -> map< string, string >
			{
				map< string, string > regions;
				for( const auto& [ region_name, region_body ] : source
					|	regex_matches( regex( "^//\\t(\\w+)[\\r\\n]([\\s\\S]*?)^//\\t\\1", ECMAScript | multiline ) )
					|	match_pair )
				{
					ensure( not contains( regions, region_name ), "duplicate figure region '" + region_name + "' in: " + name );
					string trimmed = region_body;
					while( not trimmed.empty( ) and ( trimmed.back( ) == '\n' or trimmed.back( ) == '\r' ) )
						trimmed.pop_back( );
					regions.emplace( region_name, ::std::move( trimmed ) );
				}
				ensure( contains( regions, "declarations" ), "missing declarations region in figure file: " + name );
				ensure( contains( regions, "evaluator" ), "missing evaluator region in figure file: " + name );
				return	regions;
			}

			static auto build_entry( const GLuint type_id, const string& name, const string& source ) -> entry
			{
				auto regions = extract_regions( name, source );
				return	entry{
					 type_id
					,::std::move( regions.at( "declarations" ) )
					,::std::move( regions.at( "evaluator" ) )
				};
			}

			//	load every glsl evaluator from one directory, keyed by file stem
			//	a directory cannot hold two files with the same stem and the same extension
			static auto load( const string& base_path ) -> table
			{
				__using( ::std::filesystem::, directory_iterator, is_directory )
				ensure( is_directory( base_path ), "unable to open figure directory: " + base_path );

				map< string, string > text_by_name = directory_iterator( base_path )
					|	filter( is_glsl_file )
					|	transform( read_stem_text )
					|	to;

				ensure( not text_by_name.empty( ), "no figure file found in: " + base_path );

				return	text_by_name | enumerate
					|	transform( [ ]( auto&& indexed_text )
						{
							auto&& [ index, text_entry ] = indexed_text;
							return	pair{
								 text_entry.first
								,build_entry(
									 static_cast< GLuint >( index )
									,text_entry.first
									,text_entry.second
								)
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
			template< is_figure_trait t_trait >
			auto write(
				 const loader& figure_loader
				,const position& world_position
				,const color& tint
				,const array< float, t_trait::m_parameter_count >& parameters
			) -> void
			{
				m_entries.reserve( m_entries.count( ) + 1uz );
				m_base.reserve( m_base.count( ) + 1uz );
				m_data.reserve( m_data.count( ) + t_trait::m_parameter_count );

				m_entries.push_back( {
					 figure_loader[ evaluator_identifier< t_trait >( ) ].m_type_id
					,static_cast< GLuint >( m_data.count( ) )
				} );
				m_base.push_back( { world_position, tint } );
				for( const float value : parameters )
					m_data.push_back( { value } );
			}

			template< typename t_shape >
				requires is_figure_trait< typename t_shape::descriptor >
			auto write(
				 const loader& figure_loader
				,const t_shape& shape
				,const color& tint
			) -> void
			{
				write< typename t_shape::descriptor >(
					 figure_loader
					,shape.position( )
					,tint
					,shape.parameters( )
				);
			}

			auto flush( ) const noexcept -> void
			{
				m_entries.flush( );
				m_base.flush( );
				m_data.flush( );
			}

			auto entries_id( ) const noexcept -> GLuint { return m_entries.id( ); }
			auto base_id( ) const noexcept -> GLuint { return m_base.id( ); }
			auto data_id( ) const noexcept -> GLuint { return m_data.id( ); }

		private:
			shader::storage_buffer< payload::entry >	m_entries;
			shader::storage_buffer< payload::base >		m_base;
			shader::storage_buffer< payload::data >		m_data;
		};

		static auto declaration_block( const loader::table::value_type& source_entry ) -> const string& { return source_entry.second.m_declarations; }

		//	all per-type struct and ssbo constructor declarations emitted before main
		static auto declarations( const loader& figure_loader, const size_t marker_line ) -> string
		{
			return	restored_diagnostics(
				string( figure_loader.figures( )
					|	transform( declaration_block )
					|	join_with( string_view{ "\n\n" } )
					|	to )
				,marker_line
			);
		}

		//	one dispatch case constructing figure_item and inlining its evaluator block
		static auto dispatch_case( const loader::table::value_type& source_entry ) -> string
		{
			const auto& [ name, item ] = source_entry;
			return	"\t\t\tcase " + to_string( item.m_type_id ) + "u:\n"
				+ "\t\t\t{\n"
				+ "\t\t\t\t" + name + " figure_item = ssbo_" + name + "( entry.offset );\n"
				+ item.m_evaluator
				+ "\n\t\t\t}\n"
				+ "\t\t\tbreak;";
		}

		//	integer switch dispatching on the type id assigned by the loader
		static auto dispatch( const loader& figure_loader, const size_t marker_line ) -> string
		{
			return	restored_diagnostics(
				 "\t\tswitch( entry.type_id )\n\t\t{\n"
				+ string( figure_loader.figures( )
					|	transform( dispatch_case )
					|	join_with( string_view{ "\n" } )
					|	to )
				+ "\n\t\t}"
				,marker_line
			);
		}

		//	assert every registered trait has a loaded evaluator
		static auto ensure_sources( const loader& figure_loader ) -> void
		{
			map_traits( [ & ]( const is_figure_trait auto&... descriptor )
			{
				for( const string_view name : array{ evaluator_identifier< remove_cvref_t< decltype( descriptor ) > >( )... } )
					ensure( contains( figure_loader.figures( ), string( name ) ), "missing figure evaluator: " + string( name ) );
			} );
		}
	};


	//	one-based line number of a placeholder marker inside its source
	auto line_number_at( const string& source, const string_view marker ) -> size_t
	{
		const size_t position = source.find( marker );
		ensure( position < source.size( ), "missing glsl placeholder: " + string( marker ) );
		return	1uz + count(
			 string_view{ source.data( ), position }
			,'\n'
		);
	}


	//	shared vertex storage and centroid accessors for fixed-vertex-count shapes
	template< size_t t_vertex_count >
	class vertex_shape
	{
	public:
		using	data	=	array< ::demo::position, t_vertex_count >;

		explicit vertex_shape( const data& vertices ) noexcept
			:m_vertices( vertices )
		{ }

		auto vertices( ) const noexcept -> const data& { return m_vertices; }
		auto vertices( const data& value ) noexcept -> void { m_vertices = value; }

		template< typename t_mapping >
		auto for_each( const t_mapping& mapping ) noexcept -> void
		{
			for( auto& item : m_vertices )
				mapping( item );
		}

		auto position( ) const noexcept -> ::demo::position { return *fold_left_first( m_vertices, plus ) / t_vertex_count; }
		auto position( const ::demo::position& value ) noexcept -> void
		{
			const ::demo::position offset = value - position( );
			for_each( [ & ]( ::demo::position& item ) { item += offset; } );
		}

	protected:
		data	m_vertices;
	};


	//	cpu triangle defined by three world vertices, deriving centroid, normal and gpu parameters
	class triangle : public vertex_shape< 3 >
	{
	public:
		using	descriptor	=	figure::trait::triangle;
		using	vertex_shape< 3 >::vertex_shape;

		auto normal( ) const noexcept -> direction
		{
			return	normalize( cross(
				 m_vertices[ 1 ] - m_vertices[ 0 ]
				,m_vertices[ 2 ] - m_vertices[ 0 ]
			) ) | to;
		}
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
			for_each( [ & ]( ::demo::position& item ) { item = ( center + rotate( item - center, axis, angle ) ) | to; } );
		}

		auto parameters( ) const noexcept -> array< float, descriptor::m_parameter_count >
		{
			return	concat(
					 m_vertices | lazy_transform( bind_back( minus, position( ) ) )
					,single( normal( ) )
				) | join | to;
		}

	private:
		static auto orthogonal_axis( const direction& unit ) noexcept -> direction
		{
			const auto magnitudes = unit | absolute;
			direction candidate{ };
			candidate[ *index_of( magnitudes, min( magnitudes ) ) ] = 1.0f;
			return	normalize( cross( unit, candidate ) ) | to;
		}
	};


	//	fragment template copy with every placeholder replaced by its generated content
	auto assemble_fragment(
		 const string& fragment_template
		,const figure::loader& loader
		,const map< string, string >& binding_values
	) -> string
	{
		static constexpr string_view declarations_name{ "figure-declarations" };
		static constexpr string_view dispatch_name{ "figure-dispatch" };
		const placeholder fragment( fragment_template );
		map< string, string > generated = binding_values;
		generated.emplace(
			 string( declarations_name )
			,figure::declarations(
				 loader
				,line_number_at( fragment_template, fragment.marker( declarations_name ) )
			)
		);
		generated.emplace(
			 string( dispatch_name )
			,figure::dispatch(
				 loader
				,line_number_at( fragment_template, fragment.marker( dispatch_name ) )
			)
		);
		return	fragment.apply( generated );
	}


	//	every glsl section compiled in memory with figure evaluators from the figure loader
	auto compile_shaders(
		 const figure::loader& loader
		,const map< string, string >& binding_values
	) -> shader::table
	{
		__using( ::sak::meta::, name_of )
		using enum shader::type;
		figure::ensure_sources( loader );

		const text_file template_file( string( shader_directory ) + "/figures.glsl" );
		ensure( template_file.exists( ), "unable to read shader file: " + template_file.path( ).string( ) );

		const string fragment_name( name_of( fragment ) );
		auto sections = shader::split_sections( template_file.content( ) );
		sections.at( fragment_name ) = assemble_fragment(
			 sections.at( fragment_name )
			,loader
			,binding_values
		);
		return	shader::compile( sections );
	}


	class demo_logic;


	//	window events forwarded through a full private view of the demo
	class window_handler final : public window::listener
	{
	public:
		using	geometry	=	::sak::g2i;

		explicit window_handler( demo_logic& owner ) noexcept
			:m_owner( owner )
		{ }

		void pixel_resize( const geometry::size& new_size ) override;
		void key_down( const SDL_KeyboardEvent& event ) override;
		void key_up( const SDL_KeyboardEvent& event ) override;
		void focus_lost( ) override;

	private:
		demo_logic&	m_owner;
	};


	class demo_logic final
	{
		friend class window_handler;

	public:
		using	enum	window::flag;

		demo_logic( )
			:m_application( )
			,m_window( "glsl figures", { opengl, resizable } )
			,m_context( m_window )
			,m_environment( { 0.0f, 0.0f, 0.0f, 1.0f }, 0.3f, 0.7f )
			,m_camera( 2.0f, 1.5f )
			,m_figures( )
			,m_vertex_array( )
			,m_loader( )
			,m_shaders( compile_shaders( m_loader, binding_placeholders( ) ) )
			,m_shader_program( m_shaders | values )
			,m_window_handler( make_shared< window_handler >( *this ) )
		{
			verify_bindings( );
			sync_bindings( );

			m_vertex_array.bind( );
			m_shader_program.use( );

			m_camera.view( { 0.0f, 0.0f, -2.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f } );

			m_figures.write< figure::trait::sphere >(
				 m_loader
				,{ -1.00f, 0.0f, 1.0f }
				,{ 1.0f, 0.0f, 0.0f, 1.0f }
				,{ 0.40f }
			);
			triangle blue_triangle{ triangle::data{
				 position{ -0.45f, -0.40f, 0.0f }
				,position{  0.45f, -0.40f, 0.0f }
				,position{  0.00f,  0.50f, 0.0f }
			} };
			blue_triangle.position( { 0.00f, 0.0f, 1.0f } );
			blue_triangle.normal( { 0.35f, 0.25f, -1.0f } );
			m_figures.write( m_loader, blue_triangle, { 0.0f, 0.0f, 1.0f, 1.0f } );

			m_environment.flush( );
			m_camera.flush( );
			m_figures.flush( );
			sync_bindings( );

			( *m_window_handler ).pixel_resize( m_window.pixel_size( ) );
		}

		auto run( ) -> void
		{
			__using( ::std::chrono::, duration, high_resolution_clock )
			m_window.listeners( ) += m_window_handler;

			m_frame_limiter.compute( );
			auto last_time = high_resolution_clock::now( );

			m_application.run( [ & ]( )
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

		struct key_movement
		{
			SDL_Keycode	m_key;
			size_t		m_axis;
			float		m_value;
		};

		struct storage_slot
		{
			string_view	m_placeholder;
			string_view	m_block_name;
			GLuint ( * m_buffer_id )( const demo_logic& ) noexcept;
		};

		static constexpr array< key_movement, 4 > m_bindings{ {
			 { SDLK_W, 1, 1.0f }
			,{ SDLK_S, 1, -1.0f }
			,{ SDLK_A, 0, -1.0f }
			,{ SDLK_D, 0, 1.0f }
		} };

		application	m_application;
		window		m_window;
		context		m_context;
		environment	m_environment;
		camera		m_camera;
		figure::storage	m_figures;

		static constexpr array< storage_slot, 5 > m_storage_slots{ {
			{
				 "binding-environment"
				,"environment_buffer"
				,[ ]( const demo_logic& owner ) noexcept { return owner.m_environment.buffer_id( ); }
			}
			,{
				 "binding-camera"
				,"camera_buffer"
				,[ ]( const demo_logic& owner ) noexcept { return owner.m_camera.buffer_id( ); }
			}
			,{
				 "binding-figure-entry"
				,"figure_entry_buffer"
				,[ ]( const demo_logic& owner ) noexcept { return owner.m_figures.entries_id( ); }
			}
			,{
				 "binding-figure-base"
				,"figure_base_buffer"
				,[ ]( const demo_logic& owner ) noexcept { return owner.m_figures.base_id( ); }
			}
			,{
				 "binding-figure-data"
				,"figure_data_buffer"
				,[ ]( const demo_logic& owner ) noexcept { return owner.m_figures.data_id( ); }
			}
		} };
		static_assert( m_storage_slots.size( ) <= 8uz, "storage buffer slots exceed minimum opengl binding capacity" );

		vertex_array	m_vertex_array;
		figure::loader	m_loader;
		shader::table	m_shaders;
		program	m_shader_program;
		array< GLuint, m_storage_slots.size( ) >	m_bound_ids{ };
		fps		m_frame_limiter{ 60 };
		velocity	m_velocity{ };
		shared_ptr< window_handler >	m_window_handler;

		static auto binding_placeholders( ) -> map< string, string >
		{
			map< string, string > values;
			for( const auto& [ index, slot ] : m_storage_slots | enumerate )
				values.emplace( string( slot.m_placeholder ), to_string( index ) );
			return	values;
		}

		auto verify_bindings( ) const -> void
		{
			for( const auto& [ index, slot ] : m_storage_slots | enumerate )
				ensure(
					 m_shader_program.storage_binding( string( slot.m_block_name ) ) == static_cast< GLuint >( index )
					,"unexpected storage binding for: " + string( slot.m_block_name )
				);
		}

		auto sync_bindings( ) noexcept -> void
		{
			for( const auto& [ index, slot ] : m_storage_slots | enumerate )
			{
				const GLuint current_id = slot.m_buffer_id( *this );
				if( m_bound_ids[ index ] not_eq current_id )
				{
					gl_bind_buffer_base(
						 GL_SHADER_STORAGE_BUFFER
						,static_cast< GLuint >( index )
						,current_id
					);
					m_bound_ids[ index ] = current_id;
				}
			}
		}

		auto update( const float delta_seconds ) -> void
		{
			if( m_velocity == zero )
				return;
			m_camera.move( m_velocity, delta_seconds );
			m_camera.flush( );
		}
	};


	auto window_handler::pixel_resize( const geometry::size& new_size ) -> void
	{
		const auto screen_size = planar_point{ new_size };
		m_owner.m_environment.screen_size( screen_size );
		m_owner.m_environment.flush( );

		m_owner.m_camera.viewport( screen_size );
		m_owner.m_camera.flush( );
	}

	auto window_handler::key_down( const SDL_KeyboardEvent& event ) -> void
	{
		if( event.key == SDLK_ESCAPE )
			m_owner.m_application.quit( );
		else if( event.key == SDLK_F11 and not event.repeat )
			m_owner.m_window.toggle_fullscreen( );
		else if( const auto found = find( m_owner.m_bindings, event.key, &demo_logic::key_movement::m_key ); found not_eq m_owner.m_bindings.end( ) )
			m_owner.m_velocity[ found->m_axis ] = found->m_value;
	}

	auto window_handler::key_up( const SDL_KeyboardEvent& event ) -> void
	{
		const auto found = find( m_owner.m_bindings, event.key, &demo_logic::key_movement::m_key );
		if( found not_eq m_owner.m_bindings.end( ) and m_owner.m_velocity[ found->m_axis ] == found->m_value )
			m_owner.m_velocity[ found->m_axis ] = 0.0f;
	}

	auto window_handler::focus_lost( ) -> void { m_owner.m_velocity = { }; }


} 


auto main( const int argument_count, const char* argument_values[ ] ) -> int
{
	__using( ::std::, println, vector )
	__using( ::sak::ranges::, contains )

	const vector< string > arguments( argument_values, argument_values + argument_count );
	if( contains( arguments, { "-h", "--help" } ) )
		return	println(
			"this executable renders figures through the agnostic pipeline;\n"
			"use w a s d to move the camera, f11 toggles fullscreen and escape quits"
		), exit_success;

	__using( ::demo::, demo_logic )
	try
	{
		println( "starting agnostic pipeline example" );

		demo_logic demo;
		demo.run( );

		println( "agnostic pipeline finished successfully" );
	}
	catch( const runtime_error& error )
	{
		println( "test failed: {}", error.what( ) );
		return	exit_failure;
	}

	return	exit_success;
}


