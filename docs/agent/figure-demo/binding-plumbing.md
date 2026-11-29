# Binding Plumbing

Remaining repetition in the binding plumbing of the figures demo, the reason it survives, and the direction deferred to a later cycle.

## Current Shape

The storage buffer and the slot it carries follow [Storage model](storage-model.md).

| Repeated form | Count | Reason it exists |
|---|---|---|
| slot delegator in `environment`, `camera` and `figure::storage` — `slot( )`, `entries_slot( )`, `base_slot( )`, `data_slot( )` | five | each owner keeps its storage buffer private, so the demo reaches the buffer of an owner only through the owner |
| assignment lambda in `m_storage_slots` | five | the list holds one callable per buffer, because the buffers share no type that a table could point to |

## Why It Repeats

- `storage_buffer< t_payload >` is a template, and its payload parameter decides the whole type.
- The payloads of the demo are distinct types, so the buffers are distinct types as well.
- No non-template common type exists for those buffers, so the list cannot hold a pointer to a buffer and holds a callable instead.
- The repetition comes from the absence of that type, and it disappears only when the type exists.

## Deferred Direction

- Introduce a non-template `binding_point` in `sak/opengl`, carrying the slot, the current buffer name and the rebind operation.
- `storage_buffer< t_payload >` composes a binding point instead of holding the slot itself.
- Each owner exposes its binding point, and the list of the demo holds a direct pointer to it.
- The cost to decide is the buffer name: it would exist in two places, the raii that deletes the buffer and the binding point that binds it.

## Open Decisions

| Decision | Undecided options |
|---|---|
| Which copy of the buffer name is authoritative in the deferred direction | the raii owns the name and the binding point observes it, or the binding point owns the name and the raii reads it |
| Whether the five slot delegators disappear together with the binding point | the owner exposes the binding point and drops its delegators, or the owner keeps a delegator that returns the binding point |
| Which of the two uses of the term `slot` changes name: the local reference `auto& slot = m_buffer[ 0 ]` in the method bodies of `camera`, or the method `slot( )` | the local reference keeps the term and the method changes, or the method keeps the term and the local reference takes another name |

## Resolved

| Item | Decision | Owner |
|---|---|---|
| Enumerated iteration of the list | one `indexed_slots( )` accessor | [Storage model](storage-model.md) |
| Sentinel and predicate of the unassigned slot | `unbound_index` and `is_bound`, named once in `sak::opengl` | [Storage model](storage-model.md) |
| Setters that call `ensure` | not `noexcept` | `include/sak/opengl/shader.hpp` |
| Return type of `program::storage_binding( )` | `GLuint` | `include/sak/opengl/program.hpp` |
