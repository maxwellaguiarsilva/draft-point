//	declarations
struct sphere { float radius; };

sphere ssbo_sphere( uint offset ) { return sphere( figure_data_ssbo.data[ offset ] ); }
//	declarations

//	evaluator
{
	//	opposite_leg_squared / radius_squared
	float	ratio = ( dot( local_center, local_center ) - square( along ) ) / square( figure_item.radius );
	if( ratio <= 1.0 )
	{
		float	hit_distance = along - figure_item.radius * sqrt( 1.0 - clamp( ratio, 0.0, 1.0 ) );
		result = hit_result( true
			,hit_distance
			,( hit_distance * direction - local_center ) / figure_item.radius
		);
	}
}
//	evaluator
