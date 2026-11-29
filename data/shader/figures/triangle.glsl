//	declarations
struct triangle
{
	vec3	corner_0;
	vec3	corner_1;
	vec3	corner_2;
	vec3	normal;
};

triangle ssbo_triangle( uint offset )
{
	return	triangle(
		 vec3_from( figure_data_ssbo.data, offset + 0u )
		,vec3_from( figure_data_ssbo.data, offset + 3u )
		,vec3_from( figure_data_ssbo.data, offset + 6u )
		,vec3_from( figure_data_ssbo.data, offset + 9u )
	);
}
//	declarations

//	evaluator
{
	float	denominator = dot( direction, figure_item.normal );
	if( abs( denominator ) > 1e-6 )
	{
		float	hit_distance = dot( local_center, figure_item.normal ) / denominator;
		vec3	hit_local = hit_distance * direction - local_center;
		vec3	corner_0 = figure_item.corner_0 - hit_local;
		vec3	corner_1 = figure_item.corner_1 - hit_local;
		vec3	corner_2 = figure_item.corner_2 - hit_local;
		if( min_axis( vec3(
			 dot( cross( corner_1, corner_2 ), figure_item.normal )
			,dot( cross( corner_2, corner_0 ), figure_item.normal )
			,dot( cross( corner_0, corner_1 ), figure_item.normal )
		) ) >= 0.0 )
			result = hit_result( true, hit_distance, figure_item.normal );
	}
}
//	evaluator
