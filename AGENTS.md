# DistInterleave

VarispeedDelay sets the development, design and UX standards. When the sibling
checkout is available, consult `../VarispeedDelay/AGENTS.md` for engineering
conventions and `../VarispeedDelay/STYLE.md` before changing controls.

## Scope and architecture

DistInterleave is a C++20 JUCE audio effect targeting VST3, AU on macOS, and a
custom standalone app. Read `README.md` for the controls, routing, and live cycle
semantics before changing behavior.

- `src/InterleaveEngine.h` is independent of JUCE. It captures full cycles in
  preallocated slots and alternates the selected count between two sources.
- `src/PluginProcessor.*` owns host parameters, bus negotiation, source routing,
  gain/mix smoothing, and state serialization.
- `src/PluginEditor.*` implements the editor. `src/LookAndFeel.*` provides the
  Varispeed-derived palette, typography, and control drawing.
- `src/Standalone.cpp` provides hardware routing and device settings. Keep its
  custom wrapper: JUCE's default standalone does not expose all sidechain inputs.
- `tests/EngineTests.cpp` tests DSP behavior; `tests/ProcessorTests.cpp` tests bus
  layouts, block-size independence, mixing, defaults, and state.
- `tools/AUSmoke.cpp` loads and renders the actual AU without installing it.
  `tools/Screenshot.cpp` renders the editor offscreen.

## Behavior to preserve

- A full cycle spans two sign changes, from rising crossing to rising crossing.
  Exact zero retains the previous sign. Discard an initial partial cycle.
- Cycles is an integer from 1 to 100, default 1. Count played cycles individually;
  do not require an entire multi-cycle group to fit in the capture buffer.
- Live sources keep arriving. Retain the latest completed waiting cycle and never
  overwrite the playing cycle. Preserve the documented two-second per-cycle
  fallback for silence, DC, and extremely slow signals.
- L/R defaults on stereo input, treats left/right as separate sources, and
  produces mono or identical stereo channels at every Mix setting. Its dry path
  is the average of input left and right.
- Mono main input always uses In/Sidechain, including when host automation sets
  Mode to L/R. The editor must show only the effective sidechain choice.
- Main input, sidechain, and output each support mono/stereo independently.
  An absent sidechain passes the main signal through; an enabled silent sidechain
  triggers silence handling.
- Channels defaults to Independent and is disabled in L/R. Left/Right detection
  uses the selected channel's boundaries for the whole stereo source.
- Gain is linear 0-2x after mixing, default 1x. Mix is linear 0-100%, default 100%.
  Do not add clipping, saturation, limiting, or normalization.
- Preserve existing parameter IDs (`mode`, `channels`, `cycles`, `gain`, `mix`,
  `threshold`, `silenceMode`) and saved-state compatibility. Document intentional
  changes to live latency, source selection or dry/wet behavior.
- Detect activity separately per source. Either channel keeps a stereo bus
  active. Silence needs 50 ms below threshold. Recovery is immediate.
  Mute and Bypass override Mix, even at 0%. Bypass passes the active source
  through Gain. Both silent means mute. Reset capture on activity changes.
- Preserve `DistInterleaveState`. Old sessions lack `threshold` and `silenceMode`
  (version hint 2) and must restore -90 dBFS and Mute.
- Read inputs before writing outputs. In mono-to-stereo layouts output R can
  alias sidechain L. Avoid large buffer copies. Keep work bounded per sample
  and independent of block size.

## UI and interaction

Keep the 846x330 design coordinates in `src/PluginEditor.cpp`. Scale the surface
and painting together at a fixed aspect ratio. Reuse `src/LookAndFeel.*`,
the 270-degree knobs and the 15 Hz status timer.

- Use flat surfaces, thin dividers, cyan section headings, green values and active
  states, and red signal warnings. Keep colours in the local palette and publish
  control state from the editor. Use `uiFont` / `monoFont` with `withPointHeight`.
- Click a value to type it, Shift-drag for fine adjustment and double-click to
  restore the parameter default. Test that the displayed text round-trips with
  its unit. Keep the requested value distinct from any effective DSP readout.
- Give each control hover help in the single-line footer. Show the standing hint
  when idle and technical details over `?`. Update live readouts on the message
  thread and repaint only when the displayed state changes.

## Build and verification

CMake 3.22+ fetches pinned JUCE. To reuse a local checkout, pass
`-DJUCE_SOURCE_DIR=/path/to/JUCE` at configure time. Keep local paths out of Git.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 6
ctest --test-dir build -C Release --output-on-failure
```

Extend the engine and processor tests for DSP or routing changes. Build affected
formats for wrapper changes. On macOS `au_load_and_render` uses `tools/AUSmoke.cpp`
without installing the AU and needs access to audio component services.
For an explicit AU install, `./install-au.sh` defaults to user scope and runs `auval`.

Test mono under Mode automation, independent bus widths, Mute and Bypass at
Mix 0, and a disabled vs connected silent sidechain. Inspect Channels in L/R.

Engine sanitizers can run without JUCE:

```sh
clang++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined -g \
  -Isrc tests/EngineTests.cpp -o /tmp/DistInterleaveEngineTests
/tmp/DistInterleaveEngineTests
```

### Screenshots

Build the optional `tools/Screenshot.cpp` target. Inspect the 2x PNGs for
layout, disabled states and footer clipping. These commands use a single-config
build and leave the checked-in previews untouched.

```sh
cmake --build build --config Release --target DistInterleaveShot
./build/DistInterleaveShot build/stereo.png
./build/DistInterleaveShot build/mono.png mono
./build/DistInterleaveShot build/help.png stereo 822 315
```

For the macOS standalone, open and close the window without starting hardware audio.

```sh
./build/DistInterleave_Standalone_artefacts/Release/DistInterleave.app/Contents/MacOS/DistInterleave --smoke-test
```

## Development

- Keep diffs focused. Use descriptive names and explain only non-obvious constraints.
  Use short imperative commit subjects without a trailing period. Push only on request.
- Prepare storage up front. Keep audio work bounded, with no allocation, locks,
  file I/O, logging or UI calls in the callback. Publish snapshots or atomics to the UI.
- Preserve host parameter IDs, version hints, defaults and state loading. Check old
  sessions and normalised automation separately. Appending a choice preserves indices
  but can move existing values on the host's 0-1 scale.
- Use `juce::FontOptions` and ASCII string literals for JUCE text. Keep generated
  builds and local dependencies out of Git.
- Verify code in Release with zero warnings. For documentation alone, check commands,
  paths and references.

Update `README.md` when controls, routing, targets or build commands change.

## Source provenance

Implement the interleave algorithm independently. Do not copy, translate, or link
CDP source code. The existing LookAndFeel files are reused under VarispeedDelay's
MIT option; preserve `LICENSE.txt`. JUCE and its bundled dependencies
retain their own licenses and notices.

## PluginKit verification

Read [PluginKit instructions](libs/PluginKit/AGENTS.md) before changing the shared
helpers. Update the gitlink only after publishing and verifying a shared revision.
Review `tests/parameters.txt` against the previous host contract before changing it.
Running `ContractTests` without arguments prints the current schema. Keep positional Shot arguments and the device-free Standalone smoke test.

Run from the root with a single-config Release build. The Python check runs CTest,
checks the required test names and exercises valid and invalid Shot commands.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 4
cmake --build build --config Release --target DistInterleaveShot
python3 libs/PluginKit/scripts/check.py DistInterleave contract engine processor standalone --size 846 330 --scenario "mono --layout 1:2:2" --scenario "help --hover 822,315"
```

Review `build/shots/` and report skipped AU checks (exit 77). The contract
test checks ordinary and aligned C++ new/delete on the processing thread.
On macOS it also checks malloc, calloc, realloc and free via a test-only library.
Check locks, I/O and long copies separately. Shot supports standalone
`--check-timers` on macOS and Windows. The check script verifies timer delivery. Debug tracing uses
a bounded audio queue drained by the message thread. Release omits the trace.
