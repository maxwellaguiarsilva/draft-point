# Storage Model

Consolidated design for the figures demo: how the storage buffer binding indices are owned at runtime and how the figure data is laid out across the shader storage buffers.

## Binding Slots

The binding index passed to `glBindBufferBase` names a slot inside the OpenGL context.

| Aspect | Rule |
|---|---|
| Primary key | `( context, buffer target, index )` |
| Residence | context state, one namespace per buffer target |
| Payload identity | the buffer object carries no binding; the slot holds a reference to it |
| Shader side | the block carries the number the assembler emitted, and the linked program keeps it |
| Program switching | `program::use( )` leaves the slots untouched |
| Capacity | `GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS`, at least 8 |
| Number uniqueness | two blocks of the same kind cannot share a number; the link rejects it |
| Failure mode | a wrong buffer in the right slot is read as valid data, without any diagnostic |

The demo occupies five positions in its list:

| Position | Buffer | Element |
|---|---|---|
| 0 | environment | float payload |
| 1 | camera | float payload |
| 2 | figure entries | `uint` |
| 3 | figure base | `float` |
| 4 | figure data | `float` |

The order of the list is free; the position it gives each pair is the mapping.

## Binding Ownership

- One ordered list of `( block, buffer )` pairs holds the mapping, and the position of a pair in the list is the index.
- The pipeline owns the list, because it is the only object that knows both the program and the buffers.
- The list is complete before the shader is assembled and before the buffers are created.
- The assembler projects each position into the GLSL, in place of the binding qualifier of the block.
- The pipeline projects each position into the context by binding the buffer with `glBindBufferBase`.
- Distinct numbers come from the list itself: two pairs cannot share a position, so the link rule holds by construction.
- A `static_assert` bounds the list to the minimum capacity guaranteed by the specification.
- After the link, `glGetProgramResourceiv` with `GL_BUFFER_BINDING` confirms that each block carries the position of its pair.
- The invariant of the model is that neither the GLSL nor the C++ holds a binding literal; the index exists only as a position in the list.

## Figure Storage

Each figure occupies one record in `base` and one contiguous run in `data`, referenced by one record in `entries`.

Entry buffer, one record per figure in scene order:

| Field | Type | Meaning |
|---|---|---|
| `type_id` | `uint` | selects the dispatch case |
| `offset` | `uint` | first float of the figure tail inside the data arena |

Base buffer, one record per figure, uniform stride of 7 floats:

| Offset | Content |
|---|---|
| `+0 .. +2` | `position` |
| `+3 .. +6` | `color` |

Data arena, the per-type tail addressed by the entry offset:

| Type | Tail fields | Floats |
|---|---|---|
| `sphere` | `radius` | 1 |
| `triangle` | `corner_0`, `corner_1`, `corner_2`, `normal` | 12 |

- The base record is packed as 7 floats and every read goes through `vec3_from` and `vec4_from` over `float data[]`.
- A GLSL struct with `vec3` and `vec4` members occupies 32 bytes under std430, so the record is declared as a flat float block with the `stride` header.
- The data arena holds the tail only; the position and the color belong to the base record, so a per-type struct declares only the fields of its own type.

## Generated Shape

```glsl
struct sphere { float radius; };
struct triangle { vec3 corner_0; vec3 corner_1; vec3 corner_2; vec3 normal; };

sphere ssbo_sphere( uint offset )
{
	return sphere( figure_data_ssbo.data[ offset ] );
}

triangle ssbo_triangle( uint offset )
{
	return triangle(
		 vec3_from( figure_data_ssbo.data, offset + 0u )
		,vec3_from( figure_data_ssbo.data, offset + 3u )
		,vec3_from( figure_data_ssbo.data, offset + 6u )
		,vec3_from( figure_data_ssbo.data, offset + 9u )
	);
}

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
			case 0u:
			{
				sphere figure_item = ssbo_sphere( entry.offset );
				//	block of sphere.glsl inlined here, writing result
			}
			break;
			case 1u:
			{
				triangle figure_item = ssbo_triangle( entry.offset );
				//	block of triangle.glsl inlined here, writing result
			}
			break;
		}
		if( result.hit and result.hit_distance < best_distance )
		{
			best_distance = result.hit_distance;
			best_hit = result;
			best_color = color;
		}
	}
}
```

The per-type function constructs the struct. The algorithm of the figure is inlined inside its own `case`.

## Figure Block Contract

| Name | Type | Origin |
|---|---|---|
| `result` | `hit_result` | declared before the switch, initialized with `no_hit( )` |
| `figure_item` | per-type struct | constructed inside its own case |
| `direction` | `vec3` | declared by `main` |
| `ray_origin` | `vec3` | declared by `main` |
| `local_center` | `vec3` | prelude, from the base record |
| `along` | `float` | prelude, from the base record |

- The block reaches its closing brace as its only exit; the enclosing case breaks.
- The block reports a hit by writing `result = hit_result( true, hit_distance, hit_normal )` and reports a miss by leaving `result` at `no_hit( )`.
- The block reads its per-type values through the named fields of its own struct, as `figure_item.radius` or `figure_item.corner_0`.
- The struct name is the figure name alone, matching the file stem and the reflected trait identifier.
- The prelude is computed once before the switch, from the base record, so it carries no knowledge of the figure type.

## Open Decisions

| # | Decision | Options |
|---|---|---|
| D1 | home of each per-type struct and its constructor, which cannot be declared inside the switch | A: the figure file carries struct, constructor and block with a region marker · B: field descriptor in C++ · C: struct emitted by the template |
| D2 | how the base record is found | implicit `base[ i ]` in lockstep with the entry · explicit `entry.base` field |
| D3 | guard of the prelude, which runs inside the loop | `continue` before the switch · `break` inside each case |
| D4 | sizing of the entry, base and data buffers | `reserve` in `storage_buffer` · growth with reallocation · scene budget declared by the pipeline |

Decision D1 blocks the figure file format and, through it, the loader and the assembler.

## Impact

| File | Content |
|---|---|
| `include/sak/opengl/shader.hpp` | `storage_buffer` exposes the identifier that the pipeline binds |
| `source/figures_demo.cpp` | `figure` holds the traits and the loader of the evaluator sources, the assembler emits struct, constructor and case, and `demo_logic` owns the ordered list of block and buffer pairs, the entry, base and data buffers, and the bind of each buffer at the position of its pair |
| `data/shader/figures.glsl` | one entry block, one base block and one data block, each declaring its binding through a placeholder, with a construct-and-inline case per figure type |
| `data/shader/figures/*.glsl` | named fields plus the struct and constructor region defined by D1 |
| `data/shader/figures/README.md` | the block contract with the new scope, the named fields and the base-and-offset addressing |
