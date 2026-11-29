//	declarations
struct sphere
{
	float	radius;
};

sphere ssbo_sphere( uint offset )
{
	return	sphere( figure_data_ssbo.data[ offset ] );
}
//	declarations

//	evaluator
{
	float	opposite_leg_squared = dot( local_center, local_center ) - square( along );
	float	radius_squared = square( figure_item.radius );
	if( opposite_leg_squared <= radius_squared )
	{
		float	hit_distance = along - figure_item.radius * sqrt( 1.0 - clamp( opposite_leg_squared / radius_squared, 0.0, 1.0 ) );
		result = hit_result( true
			,hit_distance
			,( hit_distance * direction - local_center ) / figure_item.radius
		);
	}
}
//	evaluator
