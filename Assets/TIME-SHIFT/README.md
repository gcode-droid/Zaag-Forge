# TIME//SHIFT GUI Asset Pack

Framework-neutral vector assets for the TIME//SHIFT temporal synthesis instrument.

## Visual direction
Dark early-2000s rack hardware meets a clean modern plugin UI: graphite and blue-green metal, lime temporal controls, cyan waveform/modulation accents, and amber meter warnings.

## Contents
- `svg/background_tile.svg`: subtle brushed-metal background
- `svg/panel_shell.svg`: recessed modular panel
- `svg/knob_48.svg`, `knob_64.svg`, `knob_88.svg`: rotary control skins
- `svg/fader_rail.svg`, `fader_cap.svg`: timeline fader parts
- `svg/timeline_2000_2010.svg`: year scale
- `svg/toggle_on.svg`, `toggle_off.svg`: toggle states
- `svg/level_meter.svg`: segmented output meter
- `svg/section_header.svg`: module title plate
- `svg/waveform_display.svg`: waveform display frame
- `svg/wordmark.svg`: product wordmark
- `styles/time_shift_tokens.css`: palette and UI tokens

## Integration
SVGs are visual skins, not interactive controls. Wire knobs, faders, meters and displays to real parameters in the host UI. In JUCE, load SVGs as Drawable assets or rasterize them at the target scale. Map the timeline's normalized parameter (0..1) to 2000..2010. Draw live knob pointers and waveform data in code.

Suggested modules: OSCILLATOR ENGINE, FILTER ENGINE, ERA FX, TIME ENGINE.
