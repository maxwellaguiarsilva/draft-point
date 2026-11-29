# Design Direction

Tone and context that govern the work on the figures demo.

## Scope

- `source/figures_demo.cpp` is the playground where the OpenGL object design is exercised.
- The demo itself is not the product. The product is the design information: which object carries which responsibility, why that boundary is congruent, and what the boundary costs.
- The author owns the decision. The assistant brings the concrete OpenGL knowledge and the trade-off, and hands the decision back.
- The author understands the design that reaches the code, because an implementation the author cannot explain carries no information for this project.

## Unit of Work

- One atomic subject per cycle, taken to full quality before the next subject starts.
- A subject is one resource, one responsibility, one contract.
- The small problem solved completely is the target, not a fragment of a large problem.

## Criterion

| Element added to the API | Cost paid by |
|---|---|
| an object | the consumer that has to create it |
| a method | the consumer that has to call it |
| a usage rule | the human and the model that have to validate compliance |

- OpenGL exposes a large surface because each semantic was expensive to derive, and deriving it was the only option available at the time.
- The direction here is the smallest contract that still covers the use spectrum of the resource.
- An architecture repeated from an existing codebase adds no information to the project.

## Covered SSBO Use Spectrum

- Dynamic runtime growth via capacity doubling into a new immutable `glNamedBufferStorage` allocation (analogous to `std::vector`), starting from a reasonable initial capacity to minimize early reallocations and rebinds.
- Future double buffering for data updates without size growth, where buffers swap across frames on the same context slot.
- Rebinding a context slot via `glBindBufferBase` when the backing GL buffer identifier changes is covered, with the ownership defined in [Storage model](storage-model.md).

## Form of an Answer

- States the responsibility in one sentence.
- States the OpenGL guarantee that the responsibility rests on.
- States the use cases covered and the use cases left outside.
- States the objects, methods and rules that the boundary adds.
- Keeps the reasoning visible, so the author can accept or reject the boundary.
