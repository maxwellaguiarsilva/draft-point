//	declarations
struct triangle { mat3 corners; vec3 normal; };

triangle ssbo_triangle( uint offset )
{
	return	triangle(
		 mat3_from( figure_data_ssbo.data, offset )
		,vec3_from( figure_data_ssbo.data, offset + 9u )
	);
}

#define edge_functions( corners, normal ) vec3( \
	 dot( cross( ( corners )[ 1 ], ( corners )[ 2 ] ), ( normal ) ) \
	,dot( cross( ( corners )[ 2 ], ( corners )[ 0 ] ), ( normal ) ) \
	,dot( cross( ( corners )[ 0 ], ( corners )[ 1 ] ), ( normal ) ) \
)
//	declarations

//	evaluator
{
	float	denominator = dot( direction, figure_item.normal );
	if( abs( denominator ) > denominator_threshold )
	{
		float	hit_distance = dot( local_center, figure_item.normal ) / denominator;
		vec3	hit_local = hit_distance * direction - local_center;
		mat3	corners = mat3_op_vec3( figure_item.corners, -, hit_local );
		if( min_axis( edge_functions( corners, figure_item.normal ) ) >= 0.0 )
			result = hit_result( true, hit_distance, figure_item.normal );
	}
}
//	evaluator
