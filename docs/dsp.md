# Compressor: DSP reference

Shared building blocks (filters, detector, oversampler, crossovers, linear-phase convolution) live in [plugin-core](https://github.com/GiorgosChr/plugin-core/blob/main/docs/dsp.md); this page covers how the Compressor uses them. Measurements are in [test-results.md](test-results.md).

## Signal flow

`key (main or external) -> low/high cut -> lookahead offset -> detector -> curve -> ballistics -> gain`

The audio path has only a delay (when lookahead is on) and one multiplication, inside optional 2x/4x oversampling.

## Detector, curve, ballistics

- Peak detection with an adjustable fall, or RMS (calibrated so that a sine reads its peak, which keeps the threshold meaning the same in every style).
- Static curve with quadratic soft knee after Giannoulis, Massberg and Reiss, *Digital Dynamic Range Compressor Design*, JAES 60(6), 2012.
- Smoothing of the gain in decibels. Attack and release are the times to cover 63 % of the way.
- Hold bridges the crests of low notes. In Clean it is at least 12 ms, which is what keeps a 50 Hz tone free of distortion.

## Feedback styles

Here the detector sees the *output*. The static curve is rewritten as a function of the output level, using the exact inverse including the knee, so the loop settles precisely where the feed-forward curve would. Attack and release are scaled by the loop gain so that the knobs keep their meaning.

## Automatic release

A second, slow envelope is charged only by sustained reduction and takes over the release when it is the deeper one. Short peaks recover at the set release, long passages about six times slower.

## Shared conventions

- Processing is 64 bit, in blocks of at most 64 samples cut on a grid that starts with the stream. Results therefore do not depend on the host's buffer size.
- Parameter changes are smoothed; nothing allocates, locks or waits on the audio thread.
- Bypass crossfades to a dry signal with the same latency.
- Input that is not a finite number is replaced by silence.
