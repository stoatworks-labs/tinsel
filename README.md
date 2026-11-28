# Tinsel

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. The pattern library is
> verified numerically by an offline harness that drives the plugin's own class in
> a headless GL context: it renders the shader at one pixel per lamp and compares
> the readback against an independent C++ implementation, **1,807,200 comparisons
> with zero disagreements** (see [Status](#status)). Both the macOS universal
> bundle and the Windows x64 DLL build in CI. v1.0.8 has been loaded into Resolume
> Arena 7.29 on macOS, where its presets were checked by Arena's own API, and
> its shipped Windows build into Arena 7.27.1 on a Windows VM with software
> rendering, where it passed the plugin-bench gate and its presets recall exactly
> too. It hasn't been run against real footage in a show, so check it in your
> own rig before trusting it in one.

Finds the outlines in a clip and lights them like a string of LEDs, as an FFGL
effect for [Resolume](https://resolume.com) Arena and Avenue. Point it at a logo
and it turns into a neon sign, a theatre marquee or a Christmas tree, depending on
how festive the client's feeling.

**Video:** [What it does, in 50 seconds](https://www.youtube.com/watch?v=-TGCxAFDMYw)

The [project page](https://stoatworks-labs.com/software/tinsel/) has the downloads, the [user guide](https://stoatworks-labs.com/software/tinsel/guide/), the video and the [browser demo](https://tinsel-demo.stoatworks-labs.com/).

![Chasing lamps round the outlines in red and green](docs/hero.jpg)

<sub>The repo's test card with a chase running round the detected outlines,
rendered by `tinseltest` (the offline harness).</sub>

## An effect never chooses a colour

That's the design, and everything else follows from it.

A pattern answers two questions about one lamp: **where in the palette** it
sits, and **how bright** it is. The palette turns the first of those into RGB.
It's how an LED controller is built, and it's why twenty patterns and sixteen
palettes are worth more than thirty-six of either: Comet on **Christmas** is a
red-and-green chaser, Comet on **Frost** is a shooting star, and neither is the
other wearing a hat.

It also means a pattern is a pure function of *(lamp, time)*, with no state and
no history, which is what makes it testable. The library exists twice, once in
C++ and once in GLSL, and the harness proves they agree.

**Twenty patterns:** Solid, Gradient, Rainbow, Colour Loop, Chase, Theater
Chase, Running Lights, Comet, Meteor, Larson Scanner, Colour Wipe, Twinkle,
Sparkle, Glitter, Fire Flicker, Breathe, Strobe, Dissolve, Colorwaves, Fairy
Lights.

**Sixteen palettes:** Colour 1, Colour 1 > 2, Rainbow, Party, Christmas, Candy
Cane, Warm White, Frost, Fire, Ocean, Forest, Sunset, Cyberpunk, Gold, Magenta,
Mono.

![The sixteen palettes](docs/palettes.png)

<sub>The baked palette table. The top two rows are black because they're drawn
from the Colour 1 and Colour 2 controls rather than from the table.</sub>

The palettes are **authored here, not imported.** WLED is EUPL-1.2 and FastLED's
gradient palettes carry cpt-city's own terms; neither is MIT, and this repo is.
Nothing was copied from either: the patterns were written from a description of
what each one does.

## Lamps or rope, from one control

![A rainbow running round a continuous neon rope](docs/neon.jpg)

Lamp Size is a radius **in pixels**. Wind it up past half the lamp spacing and
the lamps run into each other and the strip becomes a continuous rope: the
neon-sign look, from the same control rather than a second mode.

![Warm white lamps twinkling](docs/twinkle.jpg)

Wind it down and you get discrete bulbs with gaps between them.

## Finding the outline

![The edge mask on its own](docs/edges.jpg)

**Detect On** picks what "different" means between two pixels, and the choice
matters more than the operator does:

- **Luma** — ordinary brightness edges.
- **Alpha** — for a logo delivered with transparency, which already has a
  perfect outline in its alpha channel.
- **Chroma** — the boundary between two colours of *equal brightness*, which a
  luma edge detector is completely blind to and which brand artwork is full of.
- **Luma or Alpha** — both, for artwork that could arrive either way.

**Detail** runs the operator at a coarser scale, so it finds the shape of a logo
rather than the texture inside it. **Stability** is a temporal filter for
footage. It's asymmetric on purpose, rising almost instantly and falling slowly,
because the trouble on video is edges dropping out for a frame, which makes the
lamp blink.

**Background → Edges** shows the mask on its own, which is how you actually set
Sensitivity, Detail and Thickness. Judging a threshold through a layer of lamps
and glow is guesswork.

## Presets

The **Preset** control at the bottom has eight looks: Warm Twinkle, Christmas Chase,
Candy Wipe, Fire Flicker, Cyber Larson, Ocean Breathe, Party Meteor and Fairy Frost.

From v1.0.8 they're also in **Resolume's own preset menu**, the dropdown at the top of
the effect's panel, with four more the Preset control doesn't have:

- **Marquee**: warm-white lamps stepping round the outline, every third one lit.
- **Neon Sign**: a continuous pink tube with a wide glow.
- **Rainbow Rope**: a continuous rope with the rainbow drifting along it.
- **Lights Over Clip**: the default twinkle over the clip, dimmed, instead of over black.

There's nothing to install. The first time Arena or Avenue loads Tinsel, it writes them
into `Documents/Resolume Arena/Presets/Video Effects/SW Tinsel/` before Resolume reads
that folder, so they're there on the first launch. They're ordinary Resolume presets.
They leave the edge detection, Mix, Opacity, tempo sync and audio routing alone, because
those belong to your artwork and your rig. Tinsel only replaces a preset it wrote and you
haven't changed: edit one and yours stays, and delete one and it stays gone. Delete the
whole folder to get them all back. Set `STOATWORKS_ARENA_PRESETS=off` to stop it writing
anything.

## Smooth on Resolume's clock

Resolume's clock isn't small. Arena 7.29 on macOS reported 91,958 seconds to Tinsel this
morning, and in **Beat** sync at 128 BPM that's 196,000 beats. Up to v1.0.7 Tinsel handed
that to the GPU as a single float, which at that size can only move in steps of 1/64 of a
beat. At 60 fps a frame is about 1/28 of a beat, so the patterns lurched forward two or
three steps at a time, and after a week of uptime Twinkle froze outright.

From v1.0.8 the clock stays in double precision on the CPU. The GPU only gets what's left
after whole wraps of 100 cycles, plus a count of the wraps. Every fixed rate in the
pattern library fits a whole number of times into 100, so those patterns can't see a wrap.
The random time slots count on across it, and the lamps with rates of their own carry it
forward. `tinseltest --late` drives the plugin's own clock at Arena's measured time and at
ten days, and checks all three. The same check on v1.0.7's clock fails.

## What this release does not do

The strip coordinate is a **field**, not an arc length. The plugin computes a
scalar for every pixel (a spiral about the artwork's centroid by default),
quantises it into lamps, and runs the patterns on that. It doesn't trace the
contour.

So a chase **climbs the shape the way a string wound round a tree climbs it**,
which is the intended look and is faithful to what a real strip does. But it
**isn't** a chase that follows the letterform of an `S` round its own curve, and
separate parts of a shape aren't wired in series.

Contour tracing isn't written yet. The controls are already the ones it needs.

## Build

You'll need CMake and the Resolume FFGL SDK, which is a submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/tinsel
cd tinsel
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build    # → ~/Documents/Resolume Arena/Extra Effects
```

macOS builds universal (arm64 + x86_64) by default. Add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster development build.

A bundle you build yourself is unsigned, which is fine locally, since quarantine
only applies to files that arrive from a browser. The released macOS builds are
Developer ID-signed and notarised, so those need nothing either.

<!-- downloads:start -->

## Download

**[v1.0.8](https://github.com/stoatworks-labs/tinsel/releases/tag/v1.0.8)** — prebuilt for macOS, Windows and Linux. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`tinsel-1.0.8-macos-universal.dmg`](https://github.com/stoatworks-labs/tinsel/releases/download/v1.0.8/tinsel-1.0.8-macos-universal.dmg) | 303 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`tinsel-macos-universal.zip`](https://github.com/stoatworks-labs/tinsel/releases/latest/download/tinsel-macos-universal.zip) | 256 KB |
| Universal (Apple Silicon + Intel) · .zip archive (OpenFX — Resolve, Vegas, Nuke) | [`tinsel-ofx-macos-universal.zip`](https://github.com/stoatworks-labs/tinsel/releases/latest/download/tinsel-ofx-macos-universal.zip) | 279 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`tinsel-1.0.8-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/tinsel/releases/download/v1.0.8/tinsel-1.0.8-windows-x86_64-setup.exe) | 279 KB |
| x64 · .zip archive | [`tinsel-windows-x86_64.zip`](https://github.com/stoatworks-labs/tinsel/releases/latest/download/tinsel-windows-x86_64.zip) | 159 KB |
| x64 · .zip archive (OpenFX — Resolve, Vegas, Nuke) | [`tinsel-ofx-windows-x86_64.zip`](https://github.com/stoatworks-labs/tinsel/releases/latest/download/tinsel-ofx-windows-x86_64.zip) | 86 KB |

</details>

<details>
<summary><b>Linux</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .zip archive (OpenFX — Resolve, Vegas, Nuke) | [`tinsel-ofx-linux-x86_64.zip`](https://github.com/stoatworks-labs/tinsel/releases/latest/download/tinsel-ofx-linux-x86_64.zip) | 732 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/tinsel/releases](https://github.com/stoatworks-labs/tinsel/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## OpenFX — Resolve, Vegas, Nuke, Natron

The same effect also builds as an OpenFX plugin, for DaVinci Resolve (Edit and
Color pages, and Fusion), Vegas Pro, Nuke and Natron, though it's only been run in
Resolve, as a Fusion tool on macOS; the other pages and hosts are untested (see
[Status](#status)). The patterns,
palettes and controls are the same code the FFGL build runs; the temporal
stability filter is reconstructed from a short window of previous frames, so
any frame renders identically however the host reaches it.

**Resolve's Fusion page reports the frame rate on the effect but not on its clips.**
The first OpenFX builds read a clip's rate, which Fusion leaves out, and failed
every render there. Now Tinsel asks the output clip, the source clip and then the
effect, so in Fusion Speed runs at the timeline's own rate (checked at 24 and 25
fps). It assumes 24 fps, Resolve's default timeline rate, only where a host reports
no rate at all.

Grab the `tinsel-ofx-*` zip for your platform from the release and copy
`Tinsel.ofx.bundle` into the standard OpenFX folder, then restart the host:

```
macOS    /Library/OFX/Plugins/
Windows  C:\Program Files\Common Files\OFX\Plugins\
```


## Status

Verified by measurement on an M4 Max, macOS 26.4:

| Check | Result |
| --- | --- |
| GLSL patterns vs C++ patterns | 20 patterns × 8 times × 3 wrap counts × 5 intensities × 3 spreads × 251 lamps — **1,807,200 comparisons, 0 disagreements** |
| Resolume's clock (`--late`) | at Arena's clock and at ten days, across a wrap: the clock the shader gets, 14 patterns against the phase reduced in double, no lamp jumping at the wrap. v1.0.7's raw clock fails it |
| Arena presets | all 12 listed and recalled exactly in Arena 7.29 on macOS, and in Arena 7.27.1 on Windows |
| No dead controls | all **31** parameters measurably change the picture |
| Palette table | 16 rows, correct order, correct endpoints |
| macOS binary | universal (`x86_64 arm64`), exports `plugMain` |
| Windows x64 | builds green in CI, plus the NSIS installer |
| Render cost | 0.55 ms/frame at 1080p, 2.36 ms at 4K — 14% of a 60fps frame |

Run it yourself with `tools/verify.sh`.

**In Resolume:** v1.0.8 in Arena 7.29 on macOS, where all twelve presets are listed and
recall exactly. The shipped Windows build ran in Arena 7.27.1 on a Windows VM with software
rendering, through the plugin-bench gate: 9 checks passed, none failed, and 2 were skipped (the
two audio controls, which the VM has no sound device for, and Stability, which can't act
on a still picture). 31 controls moved the picture there. Direction and Reverse moved it
by less than the VM's noise, so the gate left them inconclusive. The twelve presets
recall exactly there too. Nobody has yet watched it on real footage in a show, or
on a Windows graphics driver. The OpenFX build has only been run as a tool on Resolve's
Fusion page (DaVinci Resolve Studio 21.1 on macOS, MediaIn → Tinsel → MediaOut,
2026-10-04), from v1.0.7, which fixed every render failing there. It's never been run on
Resolve's other pages, or in Vegas, Nuke or Natron. The OpenFX plugin *is* built for Linux
and proven to load on Rocky 8 in CI.
See [AGENTS.md](AGENTS.md) for the full list of what's assumed rather than
measured, and for the traps.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
