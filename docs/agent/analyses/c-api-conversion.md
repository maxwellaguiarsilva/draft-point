# C API Conversion

## Scope

- Guidelines for wrapping procedural C libraries behind typed C++ domains.
- Applies to new domains and to extensions of already converted domains.
- API surface analysis records source semantics per subject; this document records conversion rules.

## Naming and API Surface

- Convert public function names to snake_case.
- Convert public type and enumerator names to lower_snake_case.
- Remove the library's common prefix from wrapped identifiers and declare it once per domain.
- Keep source identifiers with their original spelling at the external boundary.
- Preserve generated wrapper names as the single source for boundary calls.

## Scoped Enumerations

- Model each value domain as a scoped enumeration.
- Use the source integral type as the enumeration underlying type when the C API defines one.
- Group enumerators by semantic domain.
- Split a flat heterogeneous C enumeration into one scoped enumeration per semantic domain.
- Bring enumerators into consumer scope with `using enum`.
- Model bit-flag domains with the bitmask utility over the scoped enumeration.
- Keep single-value domains as plain scoped enumerations.
- Scope an enumeration to a class when all consumers share one receiver.
- Place an enumeration at module scope when consumers span multiple receivers or context-level operations.
- Convert between the scoped enumeration and the C enumeration only at the boundary through `static_cast`.
- Constrain generic boundary entry points with the castability concept.
- Consume source constants directly at the boundary until a typed domain exists for them.

## Handles and Ownership

- Wrap an opaque C handle in an RAII class owning its lifetime.
- Parameterize the handle base with the release entry point when releases follow the same shape.
- Keep the release function and owned handle in a private destructor object.
- Expose the raw handle through a const accessor for boundary calls.
- Use non-owning wrappers for handles owned by another object.
- Reset an owned resource by replacing its RAII owner.
- Keep context-global state outside resource objects and expose state operations on demand.

## Functions as Methods

- Map the leading receiver handle to the method receiver.
- Map the remaining C parameters to method parameters.
- Name getters and setters with the same domain noun and overload on arguments.
- Return computed values instead of writing through C out-parameters.
- Group coupled scalar outputs into one value type.
- Map pointer and length pairs to spans.
- Map null-terminated character pointers to strings.
- Map C boolean results to `bool`.
- Give stable constants constexpr or default-argument status.
- Construct objects through constructors that acquire and validate their resource.
- Generate overload families from one shared template or macro body.

## Errors and Preconditions

- Translate failure returns into exceptions through the project assertion utility when failure leaves no valid object.
- Carry the source error text into the exception message.
- Translate log-producing failures into an exception carrying the complete log.
- Return booleans for queries and state predicates whose result the caller branches on.
- Return voids for state changes whose failure the wrapper treats as non-actionable.
- Convert source sentinel values to valid handles, booleans, or explicit status values at the boundary.

## Callbacks and Events

- Convert callback and user-data pairs into nested listener interfaces with virtual no-op methods.
- Define listener methods by action or state name.
- Dispatch through reflection-selected member pointers.
- Store subscriptions as weak references inside a thread-safe dispatcher.
- Expose only the registration registry publicly and keep dispatch private to the host.
- Associate callback context with the owning wrapper through an opaque property or registration slot.
- Store runtime callbacks in the wrapper and expose one method that sets or clears them.

## Loaders and Interoperability

- Isolate external headers, opaque types, and constants at the boundary of each domain.
- Accept function-pointer loaders as callable parameters constrained by a loader concept.
- Provide a specialization-detected default loader for compile-time available backends.
- Express callable, range, tuple, and cast contracts as concepts.
- Keep external identifiers reachable through generated thin wrappers when the C surface is flat.

## Deduplication

- Generate boilerplate boundary wrappers and name conversion through tooling.
- Use macros only for repeated parameter shapes at the boundary.
- Use templates and concepts for semantic genericity.
- Use reflection for member dispatch and compile-time enumeration mapping.
- Funnel overload families into one core implementation.
