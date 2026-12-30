# Compressor: manual

Compressor with eight characters, lookahead and sidechain filtering. See [parameters.md](parameters.md) for all ranges and defaults.

![Compressor](screenshot.png)

## Display

The scrolling display shows the input in grey, the output in colour and the gain reduction in red, hanging from the top. Drag the dashed line to set the threshold.

The curve on the right is the static transfer curve; the dot is the momentary level.

## Styles

| Style | Detection | Character |
|---|---|---|
| Clean | Feed-forward peak | Lowest distortion; the reference |
| Classic | Feedback peak | Softer onset, extra knee |
| Opto | Feedback RMS, automatic release | Slow and rounded, for bass and vocals |
| Vocal | Feed-forward RMS, automatic release | Even levelling with little adjustment |
| Master | Slow peak, automatic release | Wide knee for 1 to 2 dB on a mix |
| Bus | Feedback, automatic release | Glue on groups |
| Punch | Fast peak, quick release | Lets the hit through, pulls the tail |
| Pump | Fast, with hold | Audible rhythmic movement |

## Controls

- **Range** limits the reduction. 6 dB of range with a high ratio gives firm but bounded control.
- **Hold** keeps the reduction for a time before the release starts.
- **Lookahead** lets the detector act before the peak arrives. Switching it on adds a fixed 20 ms of latency; the knob then sets how much of it is used.
- **Low cut / High cut** filter only what the detector hears. A low cut near 100 Hz stops the kick from pumping the mix. **Listen SC** plays the detector signal.
- **Auto gain** adds half the reduction a full-scale signal would get.
- **Mix** blends the untouched signal in, phase-aligned, for parallel compression.
- **Oversampling** reduces aliasing from very fast attack and release settings. With moderate times it changes nothing audible.

## The window

| Control | Effect |
|---|---|
| Preset menu, `<` `>` | Factory presets, your own presets, save, show the preset folder |
| Undo, Redo | Parameter changes |
| A / B, Copy | Two complete settings to compare; Copy sends the current one to the other slot |
| Bypass | Click-free, with the delay kept, so the timing never jumps |
| Knobs | Drag, or type into the value; double-click resets |
| Level meters | Left input, right output, with peak hold; click to reset |
| Bottom right corner | Resizes the window; the size is saved with the project |

Hover over a control for an explanation.
