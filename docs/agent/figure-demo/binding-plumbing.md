# Binding Plumbing

Remaining repetition in the binding plumbing of the figures demo, the reason it survives, and the interface that carries the binding.

## Current Shape

The storage buffer and the slot it carries follow [Storage model](storage-model.md).

| Repeated form | Count | Reason it exists |
|---|---|---|
| accessor returning `bindable&` in `environment`, `camera` and `figure::storage` | five | each owner keeps its storage buffer private, so the demo reaches the buffer of an owner only through the owner |

The list carries one entry per buffer, which is the mapping itself, and each entry holds a handle to `bindable` instead of a callable.

## The Interface

| Aspect | Rule |
|---|---|
| Type | demo-side `bindable` in `source/figures_demo.cpp`, with no template parameter |
| State | none; the interface carries no data |
| Method | `virtual auto bind( GLint ) -> void = 0` and `virtual auto flush( ) const noexcept -> void = 0` |
| Destructor | `virtual ~bindable( ) = default` |
| Implementer | demo-side `storage_buffer< t_payload >` inherits `bindable` and overrides both methods over `sak::opengl::buffer` |
| Payload | `push_back`, `operator[ ]`, capacity growth and slot storage stay in the template and are not part of the interface |

- Polymorphism holds because the only virtual call, `bind( GLint )`, carries no payload.
- Each owner exposes its buffer through an accessor returning `bindable&`: `environment` and `camera` expose one buffer each, and `figure::storage` exposes three.
- The five accessors replace the five delegators that forwarded an index; the assignment of a position reaches the buffer through the interface instead of through the owner.
- The element of `m_storage_slots` carries a pointer to `bindable` instead of the assignment lambda `void ( * m_assign )( demo_logic&, GLint )`; the list keeps its placeholder and block-name fields.
- The term `slot` names the index only: `m_slot`, `indexed_slots( )` and `storage_slot`. The action is named `bind`.
- The generic buffer name exists in one place only, the raii of `sak::opengl::buffer`, and `storage_buffer::bind` reaches the indexed binding through `sak::opengl::buffer::bind`.

## Why It Repeats

- `storage_buffer< t_payload >` is a template, and its payload parameter decides the whole type.
- The payloads of the demo are distinct types, so the buffers are distinct types as well.
- The interface erases the payload, so the list holds a handle to a buffer directly and the assignment callable disappears.
- Each owner keeps its storage buffer private, so the interface leaves the owner only through an accessor, and one accessor per buffer remains: five in total.
- The accessors survive the interface because private storage keeps the buffer name, the capacity growth and the rebind under one owner.

## Resolved

| Item | Decision | Owner |
|---|---|---|
| Enumerated iteration of the list | one `indexed_slots( )` accessor | [Storage model](storage-model.md) |
| Sentinel of the unassigned slot | `-1` in the demo-side `storage_buffer` | `source/figures_demo.cpp` |
| Common type of the buffers | demo-side non-template `bindable` interface | `source/figures_demo.cpp` |
| Authoritative copy of the buffer name | none needed; the name exists only in the `sak::opengl::buffer` raii | `include/sak/opengl/buffer.hpp` |
| Fate of the five delegators | they remain accessors returning `bindable&`, because each owner keeps its storage buffer private | `source/figures_demo.cpp` |
| Term for the index and for the action | `slot` names the index; the action is `bind( GLint )` | `source/figures_demo.cpp` |
