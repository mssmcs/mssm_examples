# Cellular Automata 2026

Layout-engine port of the CellularAutomata2022 engines, with pluggable simulation flavors.

## Flavors

| Flavor | Engine | Neighborhood | Update stride |
|--------|--------|--------------|---------------|
| **Life 3x3** | Conway Life (binary) | 3×3 Moore | 1 |
| **Block 4x4** | Automata44 | 4×4 binary window → 2×2 output | 2 |

## Controls

The **status bar** (top) shows the active flavor, toroidal mode, run/pause state, speed, and the current saved rule/init index. The **library sidebar** (left) lists saved rules for the active flavor as top-level rows; **inits appear in an indented sub-list under the selected rule only** (labeled `Inits (N)`). Rule rows use full-width highlight when selected; init rows are smaller, muted, and further indented. Click a rule or init row to load it — this is not an expand/collapse accordion. Unselected rules with multiple inits show `[N inits]` as a hint. Prev/Next Rule and Prev/Next Init still work and stay in sync with the sidebar.

### Toolbar

- **Run/Pause** — toggle automatic stepping
- **Step** — advance one generation
- **Random World** — centered random-rect init (same as **R**)
- **Random Rules** — wild-band candidate: new world + random rule (same as **-**)
- **Save Rule** — append current rule + init recipe to the active flavor library
- **Prev Rule / Next Rule** — cycle saved rules for the active flavor
- **Prev Init / Next Init** — cycle inits on the current saved rule (same rule, different starting conditions)
- **Slower / Faster** — adjust steps per second
- **Life 3x3 / Block 4x4** — switch flavor (loads that engine's library)
- **History -1** — restore latest Life snapshot from ring buffer (Life only)

### Keyboard

- **Space** — run/pause
- **R** — centered `randomRect` init (24×24, 25% live for Life; 20×20, 20% for Block44)
- **Shift-R** — smaller centered `randomRect` (12×12)
- **Ctrl-R** — D4-symmetric random stamp at grid center (9×9 Life, 10×10 Block44)
- **Ctrl-Shift-R** — C4-rotational symmetric random stamp at grid center
- **T** — toggle toroidal edges
- **0-9** — new world + random rule in a density band (key 3 → ~30% live neighborhoods; key 0 → 1–9%)
- **shift-0-9** — same, but non-symmetric Life rules (Block44 orbits stay symmetric)
- **ctrl-0-9** — D4-symmetric stamp at center + random rule in that band
- **-** — wild band: random density + new world + random rule
- **S** — save current rule + init recipe to library
- **Left / Right** — previous / next saved rule
- **Shift-Left / Shift-Right** — previous / next init on the current saved rule

### Mouse

Click or drag on the grid to toggle cells. The grid is drawn with square pixels, letterboxed to fit the panel. Mouse hit-testing uses the same transform as rendering.

## Saved rules and world inits

Libraries live in the repo under per-engine folders:

```
saves/
  life3/library.json
  block44/library.json
```

Each `library.json` uses **formatVersion 2**. Each entry stores:

- **Life:** 512-element `rule` table
- **Block44:** orbit-compressed `symRule` data
- **`world`:** `{ width, height, toroidal }` — run envelope shared by all inits on the entry
- **`inits[]`:** small, reproducible initialization recipes stored **on the rule entry** (not a global pattern library)

Patterns are **rule-scoped**: a Conway glider is meaningful only paired with its ruleset. Bitmap stamps and `liveBounds` live inline in `inits[]`. Parametric kinds (`randomRect`, `symmetricRandom`) are algorithms that can be re-run on any rule, but their *outcome* is still rule-specific.

Legacy v1 entries with `seeds[]` full-grid snapshots are migrated on load to `liveBounds` (smallest bounding box around live cells). Legacy `patternId` references (`glider`, `block`, `blinker`) are migrated to inline cells on load; saves always write inline `patW` / `patH` / `cells`.

### Init kinds (`inits[]`)

| `kind` | Purpose | Key fields |
|--------|---------|------------|
| `randomRect` | Centered or absolute rect fill | `anchor`, `width`, `height`, `pctLive`, `rngSeed`, `algoVersion` |
| `stamp` | Rule-bound bitmap stamp | inline `patW`, `patH`, `cells`; `anchor` (`center` or `absolute`) |
| `symmetricRandom` | D4 or C4 symmetric random fill | `symmetry` (`d4`/`c4`), `pctLive`, `rngSeed`, `extent` (square stamp size in cells: 9 Life, 10 Block44), `algoVersion` |
| `liveBounds` | Hand-drawn / edited content | `x`, `y`, `width`, `height`, dense `cells` |

Default world sizes: **199×199** (Life, odd — centers 9×9 symmetric stamps on the middle cell) and **200×200** (Block44, even — centers 10×10 stamps on a grid intersection). Saved library entries round-trip through `oddDimension` / `evenDimension` so parity is preserved. Switching flavor resets to that flavor’s default size.

Example entry fragment:

```json
{
  "note": "Conway + glider",
  "rule": [ ...512... ],
  "world": { "width": 199, "height": 199, "toroidal": true },
  "inits": [
    {
      "name": "glider",
      "kind": "stamp",
      "anchor": "center",
      "patW": 3,
      "patH": 3,
      "cells": [0, 1, 0, 0, 0, 1, 1, 1, 1]
    }
  ]
}
```

A single rule entry may list **multiple inits** (e.g. glider vs D4-symmetric vs random rect). Use **Prev Init / Next Init** (or Shift-Left / Shift-Right) to try them without changing the rule.

**Save Rule** behavior:

- Saves rule + `world` envelope from the current simulation
- If the world was last set via **R** / **Shift-R** / **Ctrl-R** / **Ctrl-Shift-R**, saves that init recipe
- Otherwise, if live cells exist, saves a compact `liveBounds` bbox
- Otherwise, saves a default `randomRect` recipe
- If the **currently selected** library entry's rule matches the simulation, **appends** the new init to that entry's `inits[]` (instead of creating a duplicate rule row). Repeated **S** with the same init recipe is a no-op.
- If the rule changed (e.g. **0-9** / **-**) or nothing is selected, **S** creates a new library entry as before.

Applying a library entry resizes the simulation to `world.width` × `world.height`, sets toroidal mode, applies the rule, then applies the selected init (starts at `inits[0]`; use Prev/Next Init to change).

At startup the app loads the library for the active flavor and applies the current entry. If the library is empty, it falls back to random world/rules.

The save root is compiled in as `CA2026_SAVE_ROOT` (points at this project's `saves/` folder). Override with the `CA2026_SAVE_ROOT` environment variable if needed.

Commit changes under `saves/` to share discoveries across machines.

## Architecture

Simulation code lives under `src/` and talks to the UI through `IAutomatonSimulation` and `CaSimulationController`. World initialization recipes live in `src/world/` (`CaWorldInit`, `CaSeededRng`). Engine-specific rule libraries (`LifeRuleLibrary`, `Block44RuleLibrary`) are wired through `CaRuleLibrary`. Runtime step history uses `IWorldHistory` (Life only today).

### Future: stamp buffer panel (Phase C)

Legacy 2022 had a 9×9 sketch panel (`pattern` / `patternView`) for grab (**G**), stamp (**P** / Shift-P), and **Add from stamp** onto the selected rule entry. CA2026 will add a similar panel once the rule-scoped inline init model is stable:

- Edit or grab a small bitmap into a scratch buffer
- Stamp onto the world at click or center
- Append buffer contents as a new inline `stamp` init on the current library entry

This replaces any notion of a global pattern catalog with per-rule authoring, matching the rule-scoped model above.

## Build

From the `examples` bundle (Qt Creator kit recommended):

```bash
cmake --build C:/github/mssm_code/examples/build/Desktop_Qt_6_11_0_MinGW_64_bit-Debug --target cellularAutomata2026_de5d
```

Optional unit tests: configure with `-DMSSM_BUILD_TESTS=ON`, then build and run `cellular_automata2026_tests`.

See [`libraries/TESTING.md`](../../libraries/TESTING.md) for the canonical Windows/Qt workflow.
