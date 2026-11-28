# Tinsel user guide

Tinsel is an FFGL effect for [Resolume](https://resolume.com) Arena and Avenue that finds the
outlines in whatever is on the layer, hangs a string of virtual lamps along them and runs the kind
of pattern an LED controller runs: chases, comets, twinkles, fire, a scanner, a wipe. Point it at a
logo and it turns into a neon sign, a theatre marquee or a Christmas tree.

![Figures from Resolume's own demo media with their outlines lit, rendered by the plugin's own offline harness in a headless GL context rather than captured from Resolume](neon.jpg)

*Figures from Resolume's own demo media with their outlines lit, rendered by the plugin's own
offline harness in a headless GL context rather than captured from a Resolume screen. They're
actual frames through the shaders that ship.*

The idea it's built on is the one an LED controller is built on: **a pattern never chooses a
colour.** It decides *where in the palette* each lamp sits and *how bright* it is, and the palette
turns the first of those into RGB. That's why twenty patterns and sixteen palettes are worth more
than thirty-six of either: Comet on **Christmas** is a red-and-green chaser, Comet on **Frost** is
a shooting star, and neither is the other with a different colour on it.

> **Before you rely on this:** the pattern library is verified numerically. It exists twice, once
> in C++ and once in GLSL, and an offline harness runs the shader at one pixel per lamp and
> compares the result against the C++: **1,807,200 comparisons with zero disagreements**. All 31
> controls are separately confirmed to change the picture. Both the macOS universal bundle and the
> Windows x64 DLL build in CI.
>
> **It's been loaded into Resolume:** v1.0.8 in Arena 7.29 on macOS, where all twelve presets are
> listed and recall exactly, and the shipped Windows build in Arena 7.27.1 on a Windows VM with
> software rendering, where it passed the plugin-bench gate and the presets recall exactly too. It
> hasn't been run on real footage in a show, or on a Windows graphics driver. Render cost has only been measured in the offline harness on an M4 Max:
> 0.56 ms a frame at 1080p, 2.4 ms at 4K. Try it on a spare layer before you put it in a show.
>
> It's released at **v1.0.8**, which adds presets to Resolume's own menu and makes the patterns
> run smoothly on Resolume's clock in **Beat** and **Bar** sync. Before that they stuttered once
> Resolume had been running a while. See *If it looks wrong*.
>
> This codebase was created with AI assistance, directed and reviewed by a human author.

---

## Installing

Drop the plugin into Resolume's FFGL folder and restart Resolume:

```
macOS    ~/Documents/Resolume Arena/Extra Effects/
         (or /Users/Shared/Resolume Arena/Extra Effects/)
Windows  %USERPROFILE%\Documents\Resolume Arena\Extra Effects\
```

Avenue uses the same layout under its own folder name. Tinsel then shows up in the effects browser.

**Needs Resolume Arena or Avenue 7.3.1 or newer.**

The macOS builds are **Developer ID-signed and notarised**, so the bundle just loads: there's
nothing to clear and no `xattr` step. The Windows builds aren't code-signed, but plugin files
aren't gated the way `.exe` files are, so Resolume loads them normally; only the installer trips
SmartScreen, once: **More info** → **Run anyway**.

### OpenFX hosts (Resolve, Vegas, Nuke, Natron)

Tinsel also ships as an OpenFX plugin, with the same patterns, palettes and
controls. Copy `Tinsel.ofx.bundle` from the `-ofx-` download into the OpenFX
folder and restart the host:

```
macOS    /Library/OFX/Plugins/
Windows  C:\Program Files\Common Files\OFX\Plugins\
Linux    /usr/OFX/Plugins/
```

One difference worth knowing: the Stability filter is rebuilt from a short
window of previous frames each render, so very high Stability settings cost
render time and are truncated slightly compared with the Resolume build.

---

## Start here: get the outline right first

Everything downstream is lighting an outline, so **set the outline before you touch anything
else**, and set it while you can see it.

Put **Background** on **Edges**. That shows the detected mask in plain white, with no lamps, no
colour and no glow in the way. Judging a threshold through a layer of twinkling bulbs is guesswork.

Then:

1. **Detect On** — what "different" means between two pixels. This matters more than any of the
   other edge controls.
   - **Luma** — ordinary brightness edges. The right default for footage.
   - **Alpha** — for a logo delivered with transparency. Its alpha channel already contains a
     perfect outline, and running a brightness detector over it instead throws away the only clean
     signal in the frame.
   - **Chroma** — the boundary between two colours of *equal brightness*. A luma detector is
     completely blind to these, and brand artwork is full of them.
   - **Luma or Alpha** — both at once, for artwork that could arrive either way. Slightly less
     contrast on an opaque clip than plain Luma, so you may want a little more Sensitivity.
2. **Sensitivity** — how strong a boundary has to be to count. A clean black-to-white step
   measures 1.0, so the whole useful range for real footage sits low.
3. **Detail** — what *scale* the detector works at. Low finds every pixel of sensor noise; high
   finds the shape of a logo and ignores the texture inside it. On any real footage this is the
   control that separates "outline" from "confetti".
4. **Thickness** — widens the mask. A thin outline gives small tidy lamps; a thick one gives fat
   ones with more room for the glow to sit on.
5. **Softness** — how abrupt the threshold is. Wound right down, Sensitivity becomes a control
   that does nothing and then everything, and every diagonal aliases.

Then put **Background** back where you want it.

### Stability, for video

**Stability** is a filter over time, and it's the control that makes this usable on footage rather
than only on stills.

The trouble on video is edges that **drop out**. A boundary grades through the threshold for a
single frame, or sensor noise sits on a nearly-flat gradient, and the lamp blinks. So the filter is
lopsided on purpose: it rises almost instantly, and falls slowly.
An edge that appears is believed at once, so nothing is dragged behind a moving subject; an edge
that vanishes is given a few frames to come back.

Wind it up until the flicker stops and no further. At the top of its range a lamp hangs on for
about a second after its edge has gone, which starts to read as a ghost.

**On a still image it does nothing at all, and that's correct**: there's nothing to filter.

---

## Where the string runs

**Layout** decides the path the virtual strip takes across the frame.

- **Spiral** *(default)* — goes round and climbs, which is what a string of lights actually does
  when someone puts it on a tree. **Turns** sets how tightly.
- **Angle** — once round the artwork is one strip. A chase runs round the outline like a clock
  hand. This is the marquee look, and it's usually the cleanest on a logo.
- **Linear** — a straight projection across the frame, so a chase becomes a wipe. **Direction**
  sets the angle.
- **Radial** — rings running outward from the middle.
- **Random** — every lamp stays where it is, but its place in the running order is shuffled. This
  is a strip wired in an arbitrary sequence, not lamps scattered at random.

**Turns is worth understanding**, because it's the difference between lamps and streaks. A lamp is
a band laid across the strip's path. Where that band lies *along* the outline instead of across it,
the lamp gets drawn out into a smear. A tightly wound spiral meets a round logo at a shallow angle
nearly everywhere, so it smears; wound loosely it crosses close to square, and lamps read as lamps.
If your lamps look like scratches, turn **Turns** down.

**Lamps** is how many, from 8 to 1000. **Lamp Size** is each one's radius, in pixels, so a lamp is
the same size wherever it lands in the frame.

**Lamp Size is also how you get a rope.** Wind it up past half the lamp spacing and the lamps run
into one another and the strip becomes a continuous glowing line. That's the neon-sign look, and
it's the top of this one control rather than a separate mode. Wind it down for discrete bulbs with
dark gaps between them.

**Reverse** flips which way round the strip is wired. Use this rather than trying to run Speed
backwards: for a comet the two aren't the same thing, because reversing time leaves the tail on
the same side and the comet appears to travel tail-first.

---

## The patterns

**Speed** is in cycles per second, and **zero means frozen**, which is handy for a static string of
lamps.
**Intensity** is each pattern's second knob and means whatever that pattern needs it to.

**Sync** (at the bottom of the parameter list) changes what Speed means. **Free** is the default:
cycles per second, running on its own clock. **Beat** and **Bar** lock the pattern to Resolume's
BPM: Speed becomes cycles *per beat* or *per bar*, and a cycle boundary lands exactly on the
grid, so a Chase steps on the beat and a Strobe fires on the downbeat. At the default Speed
position that's one cycle per beat. Changing Speed while synced makes the pattern jump. It has
to, because the new division must land on the grid too. Prefer setting Speed first, then Sync.

**Audio** and **Audio Level** (also at the bottom) hang Resolume's spectrum along the string.
Pick an audio source on the Audio parameter, turn Audio Level up, and every lamp is gated by its
own slice of the spectrum, with low frequencies at the start of the strip. On the **Solid**
pattern that's a spectrum analyser wound round the outline; on any other pattern the lamps duck and
swell where their own band does. This is per-lamp: Resolume's own per-parameter audio link can
pump one slider, but it can't give two hundred lamps two hundred different bands.

| Pattern | What it does | What Intensity changes |
| --- | --- | --- |
| Solid | Every lamp on, one palette colour | — |
| Gradient | The palette laid along the strip, still | — |
| Rainbow | The palette laid along the strip, moving | — |
| Colour Loop | The whole strip one colour, walking the palette | — |
| Chase | Groups of lit lamps running along | How many chasers, and how tight |
| Theater Chase | Every *n*th lamp lit, stepping one at a time | The spacing, 2 to 6 |
| Running Lights | A smooth sine wave travelling along | How many waves |
| Comet | A bright head with a fading tail | Tail length |
| Meteor | A comet whose tail breaks up into debris | Tail length |
| Larson Scanner | A head that bounces end to end | Tail length |
| Colour Wipe | Fills in one colour, then back in the other | — |
| Twinkle | Each lamp fades up and down at its own rate | How many are lit at once |
| Sparkle | Brief random flashes on darkness | How many |
| Glitter | Brief random flashes over a lit strip | How many |
| Fire Flicker | Per-lamp flicker, hotter lamps further up the palette | Flicker depth |
| Breathe | The whole strip swelling and fading | — |
| Strobe | Everything on, briefly, once per cycle | Flash length |
| Dissolve | Lamps swap between two colours in random order | — |
| Colorwaves | Colour and brightness undulating out of step | — |
| Fairy Lights | Sparse, slow, warm. The classic fairy light | How many lamps take part at all |

**Colour Loop reads as nothing at all on the Mono palette**, which is correct rather than broken:
it walks the palette, and that palette is one colour.

---

## Colour

**Palette** is where a lamp's colour comes from.

The first two are drawn from the colour controls: **Colour 1** on its own, and **Colour 1 > 2** as a
blend between the two. The other fourteen are fixed gradients: Rainbow, Party, Christmas, Candy
Cane, Warm White, Frost, Fire, Ocean, Forest, Sunset, Cyberpunk, Gold, Magenta and Mono.

**Spread** is how many times the palette is laid across the strip. It only ever affects colour,
never where anything is, so turning it up recolours a chase without moving the chase.

**Saturation** pulls towards white rather than towards grey, so at zero you get white bulbs.
**Brightness** goes past 1.0 on purpose: a bulb that isn't clipping doesn't look like a bulb.

**Source Tint** multiplies each lamp by the artwork underneath it, so a logo can light its own
outline in its own colours.

---

## Output

**Glow** is the halo, and it's *added* rather than blended, because a bulb's halo is light
arriving on top of whatever's already there. **Glow Size** sets how far it spreads.

**Background** decides what the lamps sit on:

- **Black** — lamps only, on solid black.
- **Source** — lamps added over the original clip.
- **Dimmed Source** — the clip knocked back by **Dim**, with the lamps over it. Usually the most
  useful of the three on real content.
- **Transparent** — lamps only, with everything else transparent, so the layer below shows through.
- **Edges** — the detected mask in white. Not a look; it's how you set the edge controls.

**Mix** fades the whole effect back towards the untouched clip.

---

## Presets

There are two places to pick a look from.

The **Preset** control, at the bottom of Tinsel's own controls, has the eight factory looks.
Picking one sets the layout, pattern, palette and output controls together. It leaves the edge
controls (**Detect On** through **Stability**) and **Mix** alone, because those are tuned to your
artwork. Move any control it set and Preset goes back to **Custom**.

From v1.0.8 the same eight, plus four more, are also in **Resolume's own preset menu**, the
dropdown at the top of the effect's panel:

| Preset | What it is |
| --- | --- |
| **Warm Twinkle** | warm-white lamps twinkling on the default spiral: the plugin's own defaults |
| **Christmas Chase** | red and green running round the string |
| **Candy Wipe** | red and white stripes wiping along the run |
| **Fire Flicker** | every lamp a small flame, with a big soft glow |
| **Cyber Larson** | a neon eye sweeping back and forth, on the **Linear** layout |
| **Ocean Breathe** | the whole string breathing in sea colours |
| **Party Meteor** | meteors streaking through party colours |
| **Fairy Frost** | frost-blue fairy lights, barely moving |
| **Marquee** | warm-white lamps stepping round the outline, every third one lit, like a theatre sign |
| **Neon Sign** | a continuous pink tube with a wide glow. Change **Colour 1** for another colour of neon |
| **Rainbow Rope** | a continuous rope with the rainbow drifting along it |
| **Lights Over Clip** | the default twinkle over the clip, dimmed, instead of over black |

The menu ones also leave **Opacity**, **Sync** and the audio routing as they are. There's nothing
to install: the first time Arena or Avenue loads Tinsel, it writes them into
`Documents/Resolume Arena/Presets/Video Effects/SW Tinsel/` (Avenue's folder in Avenue) before
Resolume reads it, so they're there on the first launch. They're ordinary Resolume presets: save
your own next to them in the same menu. Tinsel only replaces a preset it wrote and you haven't
changed. If you edit one, your version stays. If you delete one, it stays deleted. Delete the whole
folder to get them all back. To stop Tinsel writing anything, set the environment variable
`STOATWORKS_ARENA_PRESETS` to `off` before starting Resolume.

---

## If it looks wrong

**Nothing happens at all.** Check **Background → Edges** first. If the mask is black, the detector
is finding nothing: lower **Sensitivity**, or change **Detect On**: a logo on transparency needs
**Alpha**, and two colours of the same brightness need **Chroma**.

**The whole frame lights up.** Sensitivity is too low, so the detector is finding noise. Raise it,
and raise **Detail** so it works at a coarser scale.

**The lamps are scratches, not dots.** Turn **Turns** down, or switch **Layout** to **Angle**. See
the note under "Where the string runs".

**Everything flickers on video.** Raise **Stability**. Also raise **Detail**, since most edge flicker
is the detector finding texture rather than shape.

**It looks like a glowing line, not lamps.** **Lamp Size** is past half the lamp spacing. Turn it
down, or raise **Lamps**.

**In Beat or Bar sync, the patterns stutter or stand still.** That was v1.0.7 and earlier.
Resolume's clock counts from long before you opened it: Arena on macOS sends tens of thousands of
seconds. Older versions handed that to the GPU as a single number it couldn't hold precisely,
and the patterns moved in visible steps, or stopped altogether after a few days of uptime.
Update to v1.0.8. **Free** sync was mostly unaffected, because it counts from when the effect was
added.

**There are no Tinsel presets in Resolume's menu.** They arrive with v1.0.8, and Resolume reads its
preset folder only when it starts. Restart Resolume once after installing. If they're still
missing, check that `STOATWORKS_ARENA_PRESETS` isn't set to `off`.

**A chase doesn't follow my logo's outline.** It can't in this version, I'm afraid. The strip
is a *field* across the frame, not a traced contour, so a chase climbs the shape
the way a string wound round a tree climbs it rather than following a letterform round its own
curve. Separate parts of a shape aren't wired in series either. Contour tracing is planned.

---

## Diagnostics

If the effect loads but does nothing at all, the log will say which shader failed to compile:

```
macOS    ~/Library/Logs/tinsel/tinsel.YYYY-MM-DD.log
Windows  %LOCALAPPDATA%\tinsel\logs\tinsel.YYYY-MM-DD.log
```

It records the GL vendor, renderer and version alongside, because a shader that compiles on one
machine and not another is a driver answer rather than a source one.
