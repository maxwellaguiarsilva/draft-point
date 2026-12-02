//	vertex-shader
#version 460 core

const vec2 vertices[ 4 ] = vec2[ 4 ](
	 vec2( -1.0, -1.0 )
	,vec2(  1.0, -1.0 )
	,vec2( -1.0,  1.0 )
	,vec2(  1.0,  1.0 )
);

void main( ) { gl_Position = vec4( vertices[ gl_VertexID ], 0.0, 1.0 ); }
//	vertex-shader

//	fragment-shader
#version 460 core

layout( std430, binding = {{binding-environment}} ) readonly buffer environment_buffer { uint count; uint stride; float data[]; } environment_ssbo;
layout( std430, binding = {{binding-camera}} ) readonly buffer camera_buffer { uint count; uint stride; float data[]; } camera_ssbo;
layout( std430, binding = {{binding-figure-entry}} ) readonly buffer figure_entry_buffer { uint count; uint stride; uint data[]; } figure_entry_ssbo;
layout( std430, binding = {{binding-figure-base}} ) readonly buffer figure_base_buffer { uint count; uint stride; float data[]; } figure_base_ssbo;
layout( std430, binding = {{binding-figure-data}} ) readonly buffer figure_data_buffer { uint count; uint stride; float data[]; } figure_data_ssbo;

out vec4 final_color;

#define vec2_from( data, index ) vec2( data[ ( index ) ], data[ ( index ) + 1u ] )
#define vec3_from( data, index ) vec3( data[ ( index ) ], data[ ( index ) + 1u ], data[ ( index ) + 2u ] )
#define vec4_from( data, index ) vec4( data[ ( index ) ], data[ ( index ) + 1u ], data[ ( index ) + 2u ], data[ ( index ) + 3u ] )
#define square( value ) ( ( value ) * ( value ) )
#define between( value, first, second ) ( ( value ) >= ( first ) && ( value ) <= ( second ) )
#define between_exclusive( value, first, second ) ( ( value ) > ( first ) && ( value ) < ( second ) )

struct environment
{
	vec4	background_color;
	float	ambient;
	float	volume;
	vec2	half_screen_size;
};

environment ssbo_environment( uint index )
{
	uint	base_index = index * environment_ssbo.stride;
	return	environment(
		 vec4_from( environment_ssbo.data, base_index + 0u )
		,environment_ssbo.data[ base_index + 4u ]
		,environment_ssbo.data[ base_index + 5u ]
		,vec2_from( environment_ssbo.data, base_index + 6u )
	);
}

//	position followed by the orientation basis and the pixel axes
//	both axis arrays are ordered as right, up and forward
struct camera
{
	vec3	position;
	vec3	right;
	vec3	up;
	vec3	forward;
	vec3	pixel_right;
	vec3	pixel_up;
};

camera ssbo_camera( uint index )
{
	uint	base_index = index * camera_ssbo.stride;
	return	camera(
		 vec3_from( camera_ssbo.data, base_index + 0u )
		,vec3_from( camera_ssbo.data, base_index + 3u )
		,vec3_from( camera_ssbo.data, base_index + 6u )
		,vec3_from( camera_ssbo.data, base_index + 9u )
		,vec3_from( camera_ssbo.data, base_index + 12u )
		,vec3_from( camera_ssbo.data, base_index + 15u )
	);
}

struct figure_entry
{
	uint	type_id;
	uint	offset;
};

figure_entry ssbo_figure_entry( uint index )
{
	uint	base_index = index * figure_entry_ssbo.stride;
	return	figure_entry(
		 figure_entry_ssbo.data[ base_index + 0u ]
		,figure_entry_ssbo.data[ base_index + 1u ]
	);
}

//	horizontal reductions and cyclic shifts isolated in the fragment template prelude
vec3 rotated_1( vec3 value ) { return value.yzx; }
vec3 rotated_2( vec3 value ) { return value.zxy; }
float min_axis( vec3 value ) { return min( value.x, min( value.y, value.z ) ); }
float max_axis( vec3 value ) { return max( value.x, max( value.y, value.z ) ); }
float sum_axis( vec3 value ) { return dot( value, vec3( 1.0 ) ); }

struct hit_result
{
	bool	hit;
	float	hit_distance;
	vec3	hit_normal;
};

//	the single miss outcome shared by every figure and by the dispatcher
hit_result no_hit( ) { return hit_result( false, -1.0, vec3( 0.0 ) ); }

{{figure-declarations}}

void main( )
{
	const	environment	s_environment = ssbo_environment( 0u );
	const	camera	s_camera = ssbo_camera( 0u );

	vec2	pixel_offset = gl_FragCoord.xy - s_environment.half_screen_size;
	vec3	direction = normalize( s_camera.forward + s_camera.pixel_right * pixel_offset.x + s_camera.pixel_up * pixel_offset.y );
	float	best_distance = 1e20;
	hit_result	best_hit = no_hit( );
	vec4	best_color = s_environment.background_color;

	for( uint index = 0u; index < figure_entry_ssbo.count; ++index )
	{
		figure_entry	entry = ssbo_figure_entry( index );
		uint	base_index = index * figure_base_ssbo.stride;
		vec3	position = vec3_from( figure_base_ssbo.data, base_index + 0u );
		vec4	color = vec4_from( figure_base_ssbo.data, base_index + 3u );
		vec3	local_center = position - s_camera.position;
		float	along = dot( local_center, direction );
		if( along <= 0.0 )
			continue;
		hit_result	result = no_hit( );
{{figure-dispatch}}
		if( result.hit && between_exclusive( result.hit_distance, 0.0, best_distance ) )
		{
			best_distance = result.hit_distance;
			best_hit = result;
			best_color = color;
		}
	}

	if( best_hit.hit )
		best_color.rgb *= s_environment.ambient + s_environment.volume * abs( dot( direction, best_hit.hit_normal ) );

	final_color = vec4( best_color.rgb, 1.0 );
}

//	fragment-shader
