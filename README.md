# Paradox

**Paradox** is a standalone DSP firmware for the [Hermetic Modular Alchemy Lab](https://hermeticmodular.com/modules/alchemy-lab) (V2) — a faithful recreation of the Reaktor community ensemble *h e i s h e r e* by Lazyfish.

Paradox pairs an 8-voice cross-coupled FM/RM feedback synthesizer (`who is` / `it?he is`) with an 8-voice stereo cross-coupled exponential delay reverb and per-voice dynamic Automatic Gain Control (AGC) leveler (`here?`), plus stereo external audio blending.

## Features

- **8-Voice Coupled FM/RM Feedback Synth (`who is`):** Six dual-layer (`VaR` / `RnD`) parameters (`A`, `P`, `>RM`, `>FM`, `M>`, `DEL`) with deterministic hash-seeded per-voice dispersion, live seed re-rolling on `RnD` turns, and 3-second per-voice feedback delay lines.
- **8-Voice Exponential Stereo Reverb & AGC (`here?`):** Cross-coupled left/right comb delay tank (up to 10 seconds per voice) with stereo asymmetry, in-loop 1-pole TPT high-pass and low-pass damping, per-voice envelope-dividing leveler, and external audio crossfade (`Mix`).
- **Compositional LED Feedback:** Live 8-voice hash scatter, shimmer, re-seed sparkle bursts, smooth sub-LED `VaR` pip, and unobtrusive catch indicators on Page 1; Electric Violet rings on Page 2.
- **16 QSPI Preset Slots:** Pre-seeded at first boot with 16 factory presets, modal **B3** Preset Save/Load mode (K1–K4 16-slot grid, K5 pot-catch slot selector, K6 Save/Load selector), persistent boot-slot memory across power cycles, and full [HostLink Web Programmer](https://hermeticmodular.com/program) support.
- **Modulation & Performance:** Six bipolar ±5 V CV inputs mapped to the six `who is` `VaR` parameters, plus looping parameter locks via **B1 + knob**.

## Control Surface

### Buttons

| Button | Action | Function |
| --- | --- | --- |
| **B1** | Tap | Cycle between Page 1 (`who is`) and Page 2 (`here?`) |
| **B1** | Hold + turn knob | Record or clear a looping parameter lock |
| **B2** | Tap | Toggle Page 1 between `VaR` (Deep Turquoise-Cyan, top LED) and `RnD` (Burnt Vermilion, bottom LED) |
| **B3** | Tap | Enter or cancel modal 16-slot Preset Save/Load mode (defaults to Load) |
| **B3** | Hold (in Preset mode) | Commit **Load** (`0.7 s`) or **Save** (`1.0 s`) to the selected slot and auto-exit |
| **B2 + B3** | Hold (`2 s`) | Open Alchemy Lab Settings (brightness & preset gesture UI) |

### Knobs

| Knob | Page 1 (`who is` — `VaR` / `RnD`) | Page 2 (`here?` — Reverb) |
| --- | --- | --- |
| **K1** (Top Left) | `A` / `A RND` (Amplitude) | `SizE` (0.0 – 4.0) |
| **K2** (Top Right) | `P` / `P RND` (Pitch) | `AsyM` (-4.0 – +4.0) |
| **K3** (Middle Left) | `>RM` / `>RM RND` (Ring Mod) | `Decay` (0 – 100) |
| **K4** (Middle Right) | `>FM` / `>FM RND` (FM Index) | `Mix` (0.0 = synth, 1.0 = external audio) |
| **K5** (Bottom Left) | `M>` / `M> RND` (Mod Bus Send) | `HP` (0 – 127) |
| **K6** (Bottom Right) | `DEL` / `DEL RND` (Feedback Delay) | `LP` (0 – 130) |

### Preset Save/Load Mode (B3)

Tapping **B3** opens a modal 16-slot preset browser while audio continues uninterrupted and all synth knobs remain frozen (B1 and B2 are inactive until you exit):

- **K1 – K4 (16-Slot Grid):** Four segments per knob (`K1`: slots 1–4, `K2`: 5–8, `K3`: 9–12, `K4`: 13–16).
  - Dim neutral white: unselected slot
  - Emerald-Cyan: currently loaded slot
  - Warm Gold (**Load**) or Ember Red-Orange (**Save**): selected slot cursor (pulses between Emerald-Cyan and the action color when hovering over the currently loaded slot)
- **K5 (Slot Selector):** Sweeps across slots 1–16 with pot-catch protection starting at the currently loaded slot (6 o'clock bottom pip lit when caught; dim white turning ghost pip while uncaught).
- **K6 (Save / Load Selector):** Always defaults to **Load** on entry until moved; left hemisphere selects **Save** (dim Ember Red-Orange left half-arc halo, **B3 Top** LED lit) and right hemisphere selects **Load** (dim Warm Gold right half-arc halo, **B3 Bottom** LED lit).
- **B3 (Cancel / Commit):** Tap **B3** to cancel and return to Performance Mode. Hold **B3** (`0.7 s` for Load, `1.0 s` for Save) to commit — the selected slot and **B3** LED flash bright white-gold for `300 ms` and automatically return to Performance Mode.

### Jacks

| Jacks | Signal | Function |
| --- | --- | --- |
| **J1 / J2** | Audio In L / R | Mono-summed external audio input blended into `here?` via `Mix` |
| **J3 – J8** | CV In (Bipolar ±5 V) | Modulates `A`, `P`, `>RM`, `>FM`, `M>`, and `DEL` (`VaR`) |
| **J9 / J10** | Audio Out L / R | Stereo output from the `here?` reverb and dynamic leveler |

## 8 Voice Feedback Architecture

Paradox's tone generator runs **8 parallel voices** coupled through a single shared modulation bus. Each voice can be thought of as a self-modulating Eurorack voice patched like this:

```mermaid
flowchart LR
    subgraph Voice["Single Voice (x8 Parallel Voices)"]
        VCO["Through-Zero Sine VCO (P)"]
        RM["Ring Mod + Dry/Wet (>RM)"]
        VCA["Output VCA (A)"]
        DLY["Delay (DEL) + Soft Clipper"]
        SEND["Mod Send VCA (M>)"]

        VCO --> RM --> VCA
        VCA --> DLY --> SEND
    end

    VCA -- "Voice Audio" --> OUT["8-Voice Mixer -> here? Reverb"]
    SEND -- "Sum of All 8 Voices" --> BUS(("Shared Mod Bus"))
    BUS -- "Linear TZ-FM (>FM)" --> VCO
    BUS -- "Ring Mod Input (>RM)" --> RM
```

## Project Structure

```text
├── Makefile                 Daisy / Alchemy Lab V2 build rules
├── CMakeLists.txt           IDE / clangd symbol indexing configuration
├── src/
│   ├── paradox.cpp          Hardware wiring, pages, knobs, LED rings, CV, presets
│   ├── paradox_dsp.h/.cpp   8-voice FM/RM feedback synth & exponential FDN reverb
│   ├── paradox_palette.h    LED color palette definitions
│   └── paradox_snapshots.h  16 default factory presets
└── lib/
    └── alchemy-sdk/         Alchemy framework, V2 BSP & vendored libDaisy (submodule)
```

## Requirements

- `git`
- `make`
- `arm-none-eabi-gcc`
- `dfu-util`
- `node` (optional, for `make program-live` via HostLink)

Ubuntu / Debian:

```sh
sudo apt install git make gcc-arm-none-eabi dfu-util
```

macOS (Homebrew):

```sh
brew install git make dfu-util
brew install --cask gcc-arm-embedded
```

## Building

```sh
git clone --recurse-submodules <repo-url>
cd paradox

make libdaisy    # build libDaisy once after cloning
make             # build firmware -> build/paradox.bin
```

## Flashing

Connect the Alchemy Lab front-panel USB-C port, then flash via one of:

- **DFU mode:** Press or hold **B3** during the ~2 s boot comet window until the rings breathe slowly, then run:
  ```sh
  make program-dfu
  ```
- **Live reboot & flash (no button press required):** Close any open WebSerial tab connected to the module, then run:
  ```sh
  make program-live
  ```
- **Browser:** Upload `build/paradox.bin` with the [Hermetic Modular Web Programmer](https://hermeticmodular.com/program).

## Releases

Releases are automated via [release-please](.github/workflows/release-please.yml) using [Conventional Commits](https://www.conventionalcommits.org/) on `main`:

1. **Commit with prefixes** such as `feat:` (bumps minor pre-1.0), `fix:`, or `refactor:` (bumps patch).
2. **Merge the release PR:** `release-please` maintains an open PR that updates `version.txt`, `.release-please-manifest.json`, and `CHANGELOG.md`. Merging that PR creates the `vX.Y.Z` git tag and GitHub Release.
3. **Automatic firmware artifacts:** On release creation, the `build-release` job checks out the tag (with submodules), builds the firmware, and attaches `paradox-vX.Y.Z.bin`, `paradox-vX.Y.Z.elf`, `paradox-vX.Y.Z.descriptor.json` (stamped from `paradox.descriptor.json`), and `SHA256SUMS.txt` to the release. Each binary stamps `version.txt` (`PARADOX_VERSION`) and the short commit hash (`PARADOX_GIT_HASH`) into HostLink.
4. **Updating the HostLink descriptor:** With the flashed module connected over front-panel USB-C (and any WebSerial tabs closed), run `make descriptor` to write `paradox-<tag|git_hash>.descriptor.json` (or `make descriptor DESCRIPTOR_OUT=paradox.descriptor.json` to update the repo-root descriptor directly).
5. **Manual backfill / rebuild:** To attach or rebuild artifacts for an existing release tag, run **Actions → Release → Run workflow** and enter the tag (e.g., `v0.3.0`).

## License

MIT — see [LICENSE](LICENSE). `alchemy-sdk` and `libDaisy` are independently MIT-licensed by their respective authors.
