# Storage Model

Consolidated design for the figures demo: how the storage buffer binding indices are owned at runtime and how the figure data is laid out across the shader storage buffers.

## Binding Slots

The binding index passed to `glBindBufferBase` names a slot inside the OpenGL context.

| Aspect | Rule |
|---|---|
| Primary key | `( context, buffer target, index )` |
| Residence | context state, one namespace per buffer target |
| Payload identity | the buffer inherits `bindable` and carries the slot it was assigned; the list holds a pointer to `bindable`; the rebind rule is in [Binding Ownership](#binding-ownership) |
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
- The list is complete before the shader is assembled and before the positions are projected into the GLSL; the buffers already exist at that moment.
- The assembler projects each position into the GLSL, in place of the binding qualifier of the block.
- The position is single-sourced from the list: the demo reaches the list through the single accessor `indexed_slots( )`, and the assignment of each position happens in `assign_slots( )`, which calls `bind( GLint )` on the `bindable&` the owner exposes, so every buffer receives its position a single time and no identifier is cached outside it.
- Each buffer holds the slot it was assigned; the owner exposes the buffer through an accessor returning `bindable&`, and `bind( GLint )` performs the `glBindBufferBase` call.
- The rebind belongs to the buffer: the private setter of the buffer identifier triggers it on capacity growth, when the backing GL buffer object is replaced, so the buffer binds itself to the slot it already carries.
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

- The entry locates its base record by its own position: the entry at index `i` reads `base[ i ]`, so the entry carries no base address and the two buffers are written in lockstep.
- The base record is packed as 7 floats and every read goes through `vec3_from` and `vec4_from` over `float data[]`.
- A GLSL struct with `vec3` and `vec4` members occupies 32 bytes under std430, so the record is declared as a flat float block with the `stride` header.
- The data arena holds the tail only; the position and the color belong to the base record, so a per-type struct declares only the fields of its own type.

## Buffer Sizing

- `storage_buffer` starts with a reasonable initial capacity to avoid early reallocations and rebinds, and tracks active `count` separately from `capacity`.
- `flush( )` updates `ssbo_header.m_count` and uploads the active payload range.
- When an append or write exceeds `capacity`, `storage_buffer` doubles its capacity (like `std::vector`), allocates a new immutable `glNamedBufferStorage` object, copies or writes the active contents, and replaces the previous GL buffer object.
- The rebind that follows the replacement and its ownership are defined in [Binding Ownership](#binding-ownership).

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
		if( result.hit and result.hit_distance > 0.0 and result.hit_distance < best_distance )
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
| `local_center` | `vec3` | prelude, from the base record |
| `along` | `float` | prelude, from the base record |

- Each file under `data/shader/figures/*.glsl` holds two regions separated by a region marker: a declarations region (the per-type `struct` and its `ssbo_<name>( uint offset )` constructor, emitted before `main( )`) and an evaluation block `{ ... }` (inlined inside its own `case`).
- The block reaches its closing brace as its only exit; the enclosing case breaks.
- The block reports a hit by writing `result = hit_result( true, hit_distance, hit_normal )` and reports a miss by leaving `result` at `no_hit( )`.
- The block reads its per-type values through the named fields of its own struct, as `figure_item.radius` or `figure_item.corner_0`.
- The struct name is the figure name alone, matching the file stem and the runtime figure name.
- The prelude and its `along <= 0.0` `continue` guard run once before the switch, from the base record, so they carry no knowledge of the figure type.

## Impact

| File | Content |
|---|---|
| `include/sak/opengl/program.hpp` | `program` provides the block binding query used to verify linked bindings |
| `include/sak/opengl/shader.hpp` | `sak::opengl` declares the non-template interface `bindable`, stateless, with the pure virtual `bind( GLint )` and `virtual ~bindable( ) = default`; `storage_buffer< t_payload >` inherits `bindable` and overrides `bind( GLint )`, while `flush`, `push_back`, `operator[ ]`, `id` and capacity growth stay in the template; `sak::opengl` names the unassigned slot once, as `unbound_index` with the `is_bound` predicate, shared by `program` and `storage_buffer`; `storage_buffer` exposes its identifier (`id( )`), holds the assigned position in a `GLint` initialized with `unbound_index`, validated with `ensure` inside `bind( GLint )`, separates active `count` from `capacity`, updates `ssbo_header.m_count` on `flush( )`, starts with an initial capacity and doubles it into a new immutable GL buffer; the buffer name exists only in the raii, so `bind( )` reads it from there; the ownership and the rebind trigger are defined in [Binding Ownership](#binding-ownership) and the growth in [Buffer Sizing](#buffer-sizing) |
| `source/figures_demo.cpp` | `figure` holds the runtime shape interface, loader and two-region extraction from evaluator files; `figure::storage` resolves each type id from the runtime figure name; the assembler injects per-type declarations before `main( )` and dispatch cases inside `main( )`; `demo_logic` owns the ordered list of block and buffer pairs and the `environment`, `camera` and `figure::storage` owners, and assigns the positions through `indexed_slots( )` in `assign_slots( )`; each owner exposes its buffer through an accessor returning `bindable&`, and `figure::storage` exposes three, one per buffer; the element of the list carries a pointer to `bindable` and keeps its placeholder and block-name fields; the ownership model is defined in [Binding Ownership](#binding-ownership) |
| `data/shader/figures.glsl` | five blocks ( environment, camera, figure entry, figure base and figure data ), each declaring its binding through a placeholder, plus a `{{figure-declarations}}` placeholder before `main( )` and a `{{figure-dispatch}}` placeholder inside the loop of `main( )`, where the per-type cases are injected |
| `data/shader/figures/*.glsl` | per-type `struct`, `ssbo_<name>` constructor and evaluation block separated by a region marker, reading named fields from `figure_item` |
| `data/shader/figures/README.md` | the two-region file contract with the updated scope, named fields and base-and-offset addressing |
