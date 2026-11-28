#pragma once

#include <cstdint>

/**
    What a bulb is doing at a given moment.

    **The one idea.** An effect never chooses a colour. It answers two
    questions about one bulb -- *where in the palette* it sits and *how bright*
    it is -- and the palette turns the first of those into RGB. That is how an
    LED controller is built, and it is the reason twenty effects and sixteen
    palettes are worth more than thirty-six of either: Comet on Christmas and
    Comet on Frost are not the same effect wearing a hat, they are a red-green
    chaser and a shooting star.

    It also means an effect is a pure function of (bulb, time) with no state, no
    buffer and no history -- which is what lets the whole library exist twice,
    once here for the offline harness to measure and once in GLSL for the GPU
    to run, and lets `tinseltest --effects` prove the two agree.

    **Everything below is mirrored in `Shaders.cpp`.** Every line that has a
    counterpart there carries a `//= mirrored` marker. Change one, change both,
    and run `tinseltest --effects` -- which is the only thing that will notice.
    A drifted constant does not fail the build and does not look like an error;
    it looks like the effect being slightly different from the one you designed.
*/
namespace tinsel
{

enum class Effect
{
	Solid = 0,
	Gradient,
	Rainbow,
	ColourLoop,
	Chase,
	TheaterChase,
	Running,
	Comet,
	Meteor,
	Larson,
	Wipe,
	Twinkle,
	Sparkle,
	Glitter,
	FireFlicker,
	Breathe,
	Strobe,
	Dissolve,
	Colorwaves,
	Fairy,
	Count
};

const char* EffectName( Effect effect );

/// One bulb's answer.
struct Bulb
{
	float position = 0.0f;   ///< where in the palette, 0..1 wrapping
	float brightness = 0.0f; ///< 0..1, before glow and before the edge mask
};

/**
    Evaluate one bulb.

    @param effect     which pattern
    @param s          the bulb's coordinate along the strip, 0..1, already
                      quantised to the bulb's own centre. Two pixels of the
                      same bulb must pass the same `s` or they will disagree
                      about the colour of one lamp.
    @param bulb       the bulb's integer index, for per-bulb randomness. Derived
                      from `s` upstream, and passed rather than recomputed so
                      there is one definition of which bulb this is.
    @param t          animation time in cycles: seconds already multiplied by
                      the Speed control, wrapped into 0..kWrap by SplitPhase.
                      An effect treats 1.0 as one period of whatever its
                      period means.
    @param epoch      how many whole kWraps came before `t`. Only the effects
                      with a period of their own -- random time slots, a rate
                      per lamp -- need it; see SplitPhase.
    @param intensity  the effect's second knob, 0..1. What it means is the
                      effect's business -- tail length for Comet, how many
                      lamps are lit for Twinkle, duty cycle for Strobe.
    @param spread     how many times the palette is laid across the strip.
                      Applied to `position` only, never to the geometry, so
                      turning it up recolours a chase without changing where
                      the chase is.
*/
Bulb Evaluate( Effect effect, float s, uint32_t bulb, float t, float epoch, float intensity, float spread );

/**
    How often the time an effect is given starts again from zero, in cycles.

    Resolume's clock is not small. Arena 7.29 on macOS reports 88,113 s a
    minute after it starts, and in Beat sync that is 176,000 beats. A float
    there moves in steps of 1/64 of a cycle: at 120 BPM and 60 fps a frame is
    1/30 of a cycle, so every frame lands two or three steps on and the motion
    lurches. After a week of uptime a step is longer than a frame and the
    effect updates at 15 fps. So the phase stays in double on the CPU, and the
    effect library is handed only what is left over after whole kWraps.

    100 because every rate in the library takes a whole number of cycles in
    100 -- 1, 0.5 (Larson, Wipe), 0.1 (Glitter), 0.6, 0.4 and 0.25
    (Colorwaves) -- so those effects cannot tell when it wraps. The two with
    a rate per lamp (Twinkle, Fairy Lights) carry the wraps forward through
    `epoch`, and so do the random time slots (Meteor, Sparkle, Glitter, Fire
    Flicker), so a wrap is just the next slot. Small, too: below 100 a float
    is good to 8e-6 of a cycle.

    The sines take one turn, `sin( kTau * fract( x ) )`, rather than the whole
    of `x`: the same number, but a GPU's sin is only accurate near zero, and
    100 cycles is 800 radians.
*/
constexpr float kWrap = 100.0f;//= mirrored

/// The phase as the effect library takes it: `time` in 0..kWrap and the
/// whole wraps before it. Exact for every phase a show will reach: `epoch` is
/// a whole number held exactly in a float up to 2^24 wraps.
struct ShaderClock
{
	float time  = 0.0f;
	float epoch = 0.0f;
};

ShaderClock SplitPhase( double phase );

/// PCG-style integer hash, exact in 32 bits and therefore reproducible between
/// C++ and GLSL. The usual `fract(sin(x)*43758.5)` is not: it depends on the
/// driver's sin, and two GPUs disagree about which lamps are lit.
uint32_t HashInt( uint32_t x );

/// The same hash as a float in 0..1.
float Hash01( uint32_t x );

} // namespace tinsel
