# Figure Blocks

Each `.glsl` file in this folder defines one figure type: the host extracts its declarations and evaluation block and injects them into [figures.glsl](../figures.glsl).

The host loader, region extraction, storage layout, and shader assembly live in [`source/figures_demo.cpp`](../../../source/figures_demo.cpp), following the design in [storage-model.md](../../../docs/agent/figure-demo/storage-model.md).

## File Identity

- The file stem is the figure name and matches the reflected identifier of a registered figure trait (`figure::trait::<name>`).
- The loader assigns each figure its numeric `type_id` in sorted file stem order.
- The host verifies that every registered trait has a loaded `.glsl` file in this folder before compiling the fragment shader.

## File Regions

Each figure file contains two delimited regions using comment markers made of `//`, a tab, and the region name:

- `//\tdeclarations` ... `//\tdeclarations`: holds `struct <name> { ... };` and `<name> ssbo_<name>( uint offset ) { ... }` reading the figure's tail floats from `figure_data_ssbo.data`. The host emits all declaration regions before `main( )`.
- `//\tevaluator` ... `//\tevaluator`: holds the braced evaluation block `{ ... }` inlined inside the figure's `case` in `main( )`.

The evaluation block reaches its closing brace as its only exit; the enclosing `case` provides `break`.

## Scope Contract

Every evaluation block runs inside its own `case` in `main( )` after the base prelude has run, with these names in scope:

| Name | Type | Origin |
|---|---|---|
| `result` | `hit_result` | Declared before the switch, initialized with `no_hit( )` |
| `figure_item` | `<name>` | Constructed inside the `case` via `ssbo_<name>( entry.offset )` |
| `direction` | `vec3` | Normalized world-space ray direction declared by `main( )` |
| `local_center` | `vec3` | `position - s_camera.position` computed from the base record |
| `along` | `float` | `dot( local_center, direction )` computed from the base record |

`main( )` skips the figure with `continue` whenever `along <= 0.0`, so the evaluation block can assume the figure center lies ahead of the camera. Locals declared inside the evaluation block stay scoped to its block.

## Result Contract

| Field | Type | Meaning |
|---|---|---|
| `hit` | `bool` | `true` when the ray reaches the surface |
| `hit_distance` | `float` | World-metric distance from the camera along `direction`, positive ahead of the camera |
| `hit_normal` | `vec3` | Normalized world-space surface normal at the hit point |

- On a hit, write `result = hit_result( true, hit_distance, hit_normal )`.
- On a miss, leave `result` at `no_hit( )`.
- `main( )` retains the closest hit with `result.hit && between_exclusive( result.hit_distance, 0.0, best_distance )` and shades `best_color.rgb` once after the loop with `s_environment.ambient + s_environment.volume * abs( dot( direction, best_hit.hit_normal ) )`.

## Base and Offset Addressing

- `figure_entry_ssbo` stores one `{ type_id, offset }` pair per figure.
- `figure_base_ssbo` stores one flat 7-float record per figure at `index * figure_base_ssbo.stride`: `position` at `+0 .. +2` and `color` at `+3 .. +6`.
- `figure_data_ssbo` stores the contiguous per-type tail floats starting at `entry.offset`.
- `ssbo_<name>( uint offset )` reads the per-type tail from `figure_data_ssbo.data` starting at `offset`, and the evaluation block reads named fields from `figure_item` (such as `figure_item.radius` or `figure_item.corner_0`).

## Prelude Helpers

The fragment template provides these helpers to both regions:

| Helper | Purpose |
|---|---|
| `vec2_from( data, index )` | Reads two consecutive floats as a `vec2` |
| `vec3_from( data, index )` | Reads three consecutive floats as a `vec3` |
| `vec4_from( data, index )` | Reads four consecutive floats as a `vec4` |
| `square( value )` | Squares one value |
| `between( value, first, second )` | Inclusive range test: `value >= first` and `value <= second` |
| `between_exclusive( value, first, second )` | Exclusive range test: `value > first` and `value < second` |
| `rotated_1( value )` | Cyclic shift `yzx` |
| `rotated_2( value )` | Cyclic shift `zxy` |
| `min_axis( value )` | Smallest component |
| `max_axis( value )` | Largest component |
| `sum_axis( value )` | Dot product with `vec3( 1.0 )` |
| `no_hit( )` | Shared miss outcome |
| `hit_result` | Hit outcome structure |

## Generated Shape

```glsl
//	declarations emitted before main( )

void main( )
{
	for( uint index = 0u; index < figure_entry_ssbo.count; ++index )
	{
		figure_entry entry = ssbo_figure_entry( index );
		uint base_index = index * figure_base_ssbo.stride;
		vec3 position = vec3_from( figure_base_ssbo.data, base_index + 0u );
		vec4 color = vec4_from( figure_base_ssbo.data, base_index + 3u );
		vec3 local_center = position - s_camera.position;
		float along = dot( local_center, direction );
		if( along <= 0.0 )
			continue;
		hit_result result = no_hit( );
		switch( entry.type_id )
		{
			case <type_id>u:
			{
				<name> figure_item = ssbo_<name>( entry.offset );
				//	evaluator block inlined here
			}
			break;
		}
	}
}
```

Examples in this folder: [sphere.glsl](sphere.glsl) and [triangle.glsl](triangle.glsl).
