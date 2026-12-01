# Figure Demo

This directory documents the figures demo declared in `source/figures_demo.cpp`, together with the pipeline pieces that demo consumes.

## Current Goal

- Render the figures demo in `source/figures_demo.cpp` with `data/shader/figures.glsl` and the figure evaluators under `data/shader/figures/`.

---

## Nodes

- **[Design direction](design-direction.md):** Tone, criterion and covered SSBO use spectrum that govern the work on the figures demo.
- **[Storage model](storage-model.md):** Consolidated design for the ownership of the storage buffer binding indices and for the entry, base and data figure layout.
- **[Binding plumbing](binding-plumbing.md):** The repetition that remains in the binding plumbing of the demo, the reason it survives and the `bindable` interface that carries the binding.
- **[Request log](log.md):** Laconic record of every request made for this subject, each one carrying a one-word status.

## Request log contract

- `log.md` records every request the user makes for this subject, appended in the order the requests arrive.
- Each entry is one bullet stating one atomic request laconically plus one status word.
- A request that bundles several separate actions is split into one entry per action, never logged as a single compound entry.
- The list carries no numbers: entries use plain bullets, and neither the marker nor the text restates a sequence number.
- The status word is one of `pending`, `doing`, `done`, `blocked`, or `dropped`.
- An entry is updated rather than duplicated when its request advances, so the log holds one bullet per request.
- The log is not a plan, an analysis, or a justification; it holds the request and the status word only.

## Open decisions contract

- An open decision row exists only while the document body genuinely leaves multiple viable paths undecided.
- Every option listed in an open decision remains aligned with the rest of the document until that decision is closed, and is removed together with any superseded text once resolved.
