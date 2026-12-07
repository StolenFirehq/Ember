# EMBER DSP notes

Source: `plugins/Ember/Source/EmberSaturator.{h,cpp}`. Tests: `plugins/Ember/Tests/EmberSaturatorTests.cpp`.

## Signal flow (per channel)

```
in -> input gain -+-> tilt pre-emphasis -> [up] -> drive -> shaper -> (Burn LP) -> [down]
                  |   -> tilt de-emphasis -> DC blocker -> auto-gain -> wet
                  +-> delay (= OS latency) ------------------------------> dry
out = (dry + mix * (wet - dry)) * output gain
```

The dry signal is taken after the input gain, so Mix blends two signals at the same level.
At Heat 0 and Mix 0 the output is the input delayed by `getLatencySamples()`. The tests check this to below -100 dB for every quality, in mono and stereo.

## Drive and the shapers

Heat `h` in 0..1 gives a drive gain `d = 10^(36 h / 20)` (0 to +36 dB), and the shaper sees `u = d * x`.
Each shaper satisfies `f(0) = 0` and `f'(0) = 1`, so small signals pass at unity gain.

| Mode | f(u) | Character |
|---|---|---|
| Glow | `(tanh(u + b) - tanh(b)) / (1 - tanh²(b))`, b = 0.2 | Biased tanh. The bias makes the curve asymmetric, which gives a strong 2nd harmonic at moderate drive. Subtracting `tanh(b)` keeps `f(0) = 0`. Bounded to about [-1.25, +0.84]. |
| Burn | `u / sqrt(1 + u²)` plus a one-pole LP in the oversampled domain | Algebraic soft clip with a gentler knee than tanh, which suits a tape character. The LP cutoff is `20 kHz * 0.3^h`, so it drops from about 20 kHz to about 6 kHz as Heat rises (head-loss style rolloff). |
| Blaze | `u / (1 + u⁴)^(1/4)` | Symmetric "diode" clip with a much harder knee. It gives odd harmonics only and stays C-infinity, so the oversampler can handle the aliasing. |

**Fading in the shaper.** The shaper's output is `u + min(1, 8h) * (f(u) - u)`, so it fades in over the first 12.5 % of Heat.
This makes Heat 0 exactly linear: THD is about 4e-8 for a -12 dBFS 1 kHz sine, and Heat 0 at Mix 100 is transparent to within the oversampling filters' passband ripple.
Without the fade, plain tanh would add about 0.5 % THD at -12 dBFS even at 0 dB of drive.

`EmberSaturator::transfer(x, heat, mode)` is exactly this static curve, without the filters or auto-gain. Its output stays below 1.3 in magnitude for x in ±1.

Measured at Heat 0.5, 4x oversampling, 1 kHz sine at -12 dBFS:

| Mode | THD | H2/H1 | H3/H1 |
|---|---|---|---|
| Glow | 18 % | 7.3 % | 16 % |
| Burn | 17 % | ~0 | 17 % |
| Blaze | 20 % | ~0 | 19 % |

At Heat 0.25, Glow's 2nd harmonic is larger than its 3rd (5.8 % against 3.3 %).

**Mode switch.** When the mode changes, the old and new shapers both run for 10 ms with a linear crossfade.
The Burn LP always runs. Its wet amount follows the crossfade weight, so the filter state is never stale.

## Tilt (Tone)

The Tone control uses a first-order tilt filter `H(s) = k (s + w/k) / (s + w k)`, with w at 800 Hz and `k = 2^tone`.
The gain is 1/k at DC, k at high frequencies and 1 at 800 Hz, which gives ±6 dB at the extremes.
The filter is discretised with the bilinear transform, prewarped at 800 Hz.

The de-emphasis filter is the exact inverse, with the zero and pole swapped. The tilt therefore changes what gets saturated: Tone + drives the highs harder. The net linear response stays flat.
The coefficients are recomputed every sample from the smoothed Tone value (one `exp2` per sample, shared across channels).

## DC blocker

A one-pole high-pass filter, `y = x - x1 + R y1`, with `R = exp(-2π · 7 Hz / fs)`.
It sits after de-emphasis and removes the offset that Glow's asymmetry creates on loud signals.

## Auto gain

This is a static compensation, so it does not pump. Glow's slope at zero is not unity under drive, so the gain is measured as a secant:

`g = (transfer(a) - transfer(-a)) / 2a`, with a = 0.125 (-18 dBFS peak)

The wet signal is multiplied by `1/g`. In words: a signal at about -18 dBFS comes out at about the same level whatever the Heat setting.
Louder material still gets squashed, which is the point of a saturator. The gain is computed in `setParams()` (a few `tanh` calls) and then smoothed.
In the test at -12 dBFS, the fundamental drops from -12 dB to about -16 dB at Heat 1.

## Oversampling

`juce::dsp::Oversampling` uses half-band **FIR equiripple** filters at maximum quality with **integer latency**.
All four stages (1x, 2x, 4x and 8x) are built and initialised in `prepare()`.
`setQuality()` only changes an index, resets the new stage and the dry delay, and updates the delay amount, so it does not allocate.

| Quality | Latency at 48 kHz |
|---|---|
| 1x | 0 samples |
| 2x | 49 samples |
| 4x | 61 samples |
| 8x | 65 samples |

**Trade-off.** Polyphase IIR filters would have much lower latency and cost less CPU, but their phase is non-linear and their latency is fractional and frequency-dependent.
In that case the dry/wet mix would comb-filter, and the latency the plugin reports would be approximate.
Linear-phase FIR filters (padded to an integer delay by JUCE) give an exact latency.
That keeps parallel (Mix) use and the host's delay compensation phase-coherent, which matters more for a mix-bus saturator than a few extra milliseconds.

The dry path uses a `juce::dsp::DelayLine` (no interpolation), preallocated for the largest latency.

## Real-time notes

- `prepare()` allocates everything. `process()`, `setParams()` and `setQuality()` never allocate or lock.
- `process()` splits host blocks larger than `maxBlockSize` into chunks.
- Input, Heat, Tone, Mix, Output and the auto-gain factor are all smoothed with linear `SmoothedValue`s over 30 ms. The first `setParams()` after `prepare()` sets the values directly, with no ramp.
- Filter states are passed through `snapToZero` once per chunk, on top of the processor's `ScopedNoDenormals`.
- Pass `process()` blocks with exactly the channel count given to `prepare()`. JUCE's internal fractional-delay line asserts (in debug builds) if the block has fewer channels than the oversampler was prepared with.
