# C API Conversion

## Scope

- Guidelines for wrapping procedural C libraries behind typed C++ domains.
- Applies to new domains and to extensions of already converted domains.
- API surface analysis records source semantics per subject; this document records conversion rules.

## Layer Boundary

- Model each source object as a C++ class with methods and typed values.
- Use the object class as the semantic type across the public API in place of source ID-named types and raw pointers.
- Keep source handles, numeric IDs, and C structs inside the class implementation and expose raw identity through one const `id()` accessor for boundary calls.
- Translate each source operation into an object method, RAII owner, typed value, or listener.
- Give every resource and domain-operation class semantic behavior beyond reproducing the source type shape.
- Model state-only source descriptors as typed value aggregates whose fields and boundary converters carry the semantics.
- Keep boundary factories and converters (`from_raw`, `from_id`, `from_sdl`, `to_sdl_*`) private to owning classes or internal to the boundary layer.
- Audit public signatures for source ID-named types, raw handles, and source structs before validating a domain.

## Naming and API Surface

- Convert public function names to snake_case.
- Convert public type and enumerator names to lower_snake_case.
- Remove the library's common prefix from wrapped identifiers and declare it once per domain.
- Keep source identifiers with their original spelling at the external boundary.
- Preserve generated wrapper names as the single source for boundary calls.
- Import symbols with the `__using` family from `include/sak/using.hpp` (`__using`, `__using_alias`, `__using_inline`, `__using_static`, `__using_constexpr`).
- Expand repeated macro invocations with `__use_macro` and `__use_macro_list` from `include/sak/using.hpp`.

## Scoped Enumerations

- Model each value domain as a scoped enumeration.
- Use the source integral type as the enumeration underlying type when the C API defines one.
- Group enumerators by semantic domain.
- Split a flat heterogeneous C enumeration into one scoped enumeration per semantic domain.
- Bring enumerators into consumer scope with `using enum`.
- Model bit-flag domains with `sak::pattern::bitmask< t_enum >` from `include/sak/pattern/bitmask.hpp`; the consuming enumeration owns power-of-two values, construction accepts variadic or initializer-list flags, mutation uses `use`, `remove`, `toggle`, `clear`, queries use `all` and `any`, and raw state reads through `value`.
- Keep single-value domains as plain scoped enumerations.
- Scope an enumeration to a class when all consumers share one receiver.
- Place an enumeration at module scope when consumers span multiple receivers or context-level operations.
- Convert between the scoped enumeration and the C enumeration only at the boundary through `static_cast`.
- Constrain generic boundary entry points with `sak::is_castable_enum< t_enum, t_target >` from `include/sak/concepts.hpp`.
- Map enumerator names and values with `sak::meta::kind_of< t_enum >` and `sak::meta::name_of` from `include/sak/meta/meta.hpp` instead of hand-written tables or switches.
- Consume source constants directly at the boundary until a typed domain exists for them.

## Handles and Ownership

- Wrap an opaque C handle in an RAII class owning its lifetime.
- Parameterize a handle base with the release entry point when releases follow the same shape.
- Keep the release function and owned handle in a private destructor object.
- Expose the raw handle through the const `id()` accessor for boundary calls.
- Use non-owning class instances for handles owned by another object.
- Keep boundary constructors and converters (`from_raw`, `from_id`, `from_sdl`, `to_sdl_*`) private to the owning classes or internal to the boundary layer.
- Model numeric-ID objects as classes with the object operations, with the numeric ID available through `id()`.
- Replace source struct fields with typed values; keep the raw source struct private to the boundary layer.
- Reset an owned resource by replacing its RAII owner.
- Keep context-global state outside resource objects and expose state operations on demand.
- Declare special member contracts with the macros from `include/sak/macro/class_helpers.hpp` (`delete_copy_ctc`, `delete_move_ctc`, `delete_copy_move_ctc`, `use_default_copy_ctc`, `use_default_move_ctc`, `use_default_copy_move_ctc`, `use_non_default_copy_ctc`, `use_non_default_move_ctc`, `use_non_default_copy_move_ctc`, `use_default_dtc`, `use_non_default_dtc`).

## Functions as Methods

- Map the leading receiver handle to the method receiver.
- Map the remaining C parameters to method parameters.
- Name getters and setters with the same domain noun and overload on arguments.
- Return computed values instead of writing through C out-parameters.
- Group coupled scalar outputs into `sak::point< t_scalar, num_dimensions >` from `include/sak/geometry/point.hpp`, `sak::geometry< t_point >` from `include/sak/geometry/geometry.hpp`, or the predefined aliases `sak::g2i`, `sak::g3i`, `sak::g2f`, `sak::g3f`; read dimensions through the axis closures such as `geometry::width`, `geometry::height`, `geometry::left`, and `geometry::top`.
- Map pointer and length pairs to `std::span`, using `sak::byte` from `include/sak/sak.hpp` for byte spans.
- Map null-terminated character pointers to `string` exposed by `include/sak/string.hpp`.
- Map C boolean results to `bool`.
- Give stable constants constexpr or default-argument status.
- Construct objects through constructors that acquire and validate their resource.
- Materialize C ranges and containers with `sak::ranges::to` from `include/sak/ranges/to.hpp`.
- Transform elements lazily with `sak::ranges::lazy_transform` from `include/sak/ranges/transform.hpp`.
- Generate overload families from one shared template or macro body; constrain homogeneous parameter packs with `sak::is_same_decayed< t_first, t_rest... >` from `include/sak/concepts.hpp`.

## Errors and Preconditions

- Translate failure returns into exceptions with `sak::ensure( expression, message )` from `include/sak/ensure.hpp`.
- Carry the source error text into the exception message.
- Translate log-producing failures into `::std::runtime_error` with the complete log.
- Return booleans for queries and state predicates whose result the caller branches on.
- Return voids for state changes whose failure the wrapper treats as non-actionable.
- Convert source sentinel values to valid handles, booleans, or explicit status values at the boundary.

## Callbacks and Events

- Convert callback and user-data pairs into nested listener interfaces with virtual no-op methods.
- Define listener methods by action or state name.
- Compute subscription masks through `sak::meta::override_model< t_listener, t_derived >` and reflected virtual methods from `include/sak/meta/meta.hpp`.
- Dispatch through `sak::pattern::dispatcher< t_listener >` and expose only `sak::pattern::listener_registry< t_listener >` from `include/sak/pattern/dispatcher.hpp`.
- Register listeners with `listener_registry::operator+=` and `::std::shared_ptr< t_derived >`; the dispatcher stores weak references, serializes access, and collects listener exceptions into its `expected` error list.
- Select listener slots through `sak::meta::method_pointer< t_method >` from `include/sak/meta/meta.hpp` and the dispatcher's reflected `dispatch< t_method >`.
- Associate callback context with the owning wrapper through an opaque property or registration slot.
- Store runtime callbacks with `::std::function` and constrain callable contracts with `sak::is_callable< t_callable, t_args... >` from `include/sak/concepts.hpp`.
- Expose one method that sets or clears a stored callback.

## Loaders and Interoperability

- Isolate external headers, opaque types, and constants at the boundary of each domain.
- Accept function-pointer loaders as callable parameters constrained by `sak::is_callable< t_loader, t_function_pointer >`, adding return and conversion requirements in the domain concept.
- Provide a specialization-detected default loader for compile-time available backends.
- Express callable, range, tuple, and cast contracts with the concepts from `include/sak/concepts.hpp` (`is_callable`, `is_tuple`, `is_class`, `is_union`, `is_enum`, `is_castable_enum`, `is_same_decayed`).
- Keep external identifiers reachable through generated thin wrappers when the C surface is flat.

## Deduplication

- Generate boilerplate boundary wrappers and name conversion through tooling.
- Use macros only for repeated parameter shapes at the boundary.
- Use templates and concepts for semantic genericity.
- Use `sak::pattern::cast< t_target >` from `include/sak/pattern/cast.hpp` for generic scalar and range conversion.
- Use `sak::pattern::value_or` from `include/sak/pattern/value_or.hpp` for lookup with a default fallback.
- Use `sak::pattern::tupled` from `include/sak/pattern/tupled.hpp` when mapping a tuple of arguments into one callable.
- Use reflection for member dispatch and compile-time enumeration mapping.
- Funnel overload families into one core implementation.
