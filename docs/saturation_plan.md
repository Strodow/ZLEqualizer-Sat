# Saturation Feature Implementation Plan

## 1. Overview
The goal is to implement per-band saturation (waveshaping) within ZLEqualizer. This will add new functionality allowing the user to select the saturation type (Soft, Hard, Convex, Asymmetric, etc.) and dial in parameters like "Drive", "Mix", and potentially DC Filtering per EQ band. The controls will be situated in the band properties panel, possibly as a new row.

## 2. Architecture Additions

### 2.1 State & Parameters (`source/zlp/zlp_definitions.hpp`)
We need to introduce new parameters for each of the $N$ bands in `zlp::getParameterLayout()`.
Suggested parameters per band (with suffix like `0`, `1`, etc.):
- `PSatON`: Boolean to enable/disable saturation for the band.
- `PSatType`: Choice parameter for the saturation shape.
  - *Choices*: "Soft", "Hard", "Convex", "Asymmetric", "Concave", "Foldback", etc.
- `PSatDrive`: Float parameter for Drive amount.
- `PSatMix`: Float parameter for Mix (Dry/Wet).
- `PSatDCFilter`: Boolean or Float for a DC blocker filter (important for asymmetrical distortion).
- `PSatSymmetry` (Optional): Parameter to tweak symmetry if the curve allows continuous control instead of discrete choices.

These should be added inside the main loop for `kBandNum` bands.

### 2.2 DSP Processing (`source/dsp/` and `PluginProcessor.cpp`)
1. **New DSP Module:** Create a `source/dsp/saturation` module or classes to handle waveshaping. This should ideally:
   - Provide a common interface for different waveshapers.
   - Implement polynomial, trigonometric, or piecewise functions for standard shapes (Convex, Concave, Foldback, Rectify, etc.).
   - Include SIMD optimizations using KFR where possible, just like the rest of the EQ filters.
2. **Integration:**
   - Integrate the saturation module into the band processing chain. Currently, bands are processed through `zldsp::EQFilter` or similar structures.
   - If saturation runs *after* the EQ band filter or *in parallel*, this changes the architecture. It typically sits as a non-linear stage after the band's linear filter (if bands are in series), or on the output of a crossover (if parallel). Given this is a standard EQ, we need to decide if saturation happens pre or post the band filter, or if it applies to the entire signal using a crossover.
   - Wait, if it's "per band" in a traditional EQ (which is serial biquads), applying non-linear distortion inside a serial chain will generate harmonics that feed into the next band. If that's the desired behavior, we just insert a waveshaper after each biquad stage.

### 2.3 UI Components (`source/panel/` & `source/gui/`)
1. **Saturation Control Panel:**
   - We need to add UI elements in the band properties area, likely within `left_control_panel.cpp` or `sub_left_control_panel.cpp` where band-specific parameters (like Freq, Gain, Q, Dynamic controls) are shown.
   - Create a new row or sub-panel for Saturation when a band is selected.
   - **Waveshaper Display:** Create a custom `juce::Component` (e.g., `SaturationCurveDisplay`) to visualize the selected saturation curve. This component should draw the input vs. output mapping $y = f(x)$ and update visually when Drive or Mix changes.
2. **Parameter Attachments:**
   - Create `source/zlp/saturation_attach.cpp` (similar to `filter_dynamic_attach.cpp`) to handle connecting the UI parameters to the AudioProcessorValueTreeState.
   - Attach knobs for `Drive`, buttons for `DC Filter`, and a combo box or visual selector for `Saturation Type`.

## 3. Implementation Steps
1. ~~**State:** Define the new parameters in `zlp_definitions.hpp` and make sure they save/load correctly.~~ (Done: Added `PSatON`, `PSatType`, `PSatDrive`, `PSatMix`, `PSatDCFilter` to layout)
2. ~~**DSP Basics:** Write the base `Waveshaper` class and implement a few basic algorithms (Soft clip, Hard clip). Include a simple DC blocking filter.~~ (Done: Created `Waveshaper` in `source/dsp/saturation/saturation.hpp` with Soft, Hard, Convex, Asymmetric, Concave, and Foldback types, along with DC blocker).
3. ~~**Integration (DSP):** Insert the `Waveshaper` into the audio processing callback for each band, respecting the `Drive` and `Mix` parameters.~~ (Done: Added `Waveshaper` to `zlp::Controller` logic. Evaluated inside `processOneBandDynamic` directly after the dynamic filters step, applying per-band saturation. Also created `SaturationAttach` class to bind UI APVTS params to the controller).
4. ~~**UI Structure:** Modify the band selection panel to accommodate the new Saturation controls (knobs, toggles, combobox for type).~~ (Done: Implemented `SaturationControlPanel` and added `kSaturationPanel` flag. Hooked it up to `ControlPanel` and added a toggle button to `SubLeftControlPanel`.)
5. ~~**UI Visualization:** Implement the visual graph that draws the currently selected shaping curve.~~ (Done: Added `SaturationCurveDisplay` to `SaturationControlPanel` which graphs the transfer function `y = f(x)` using the `Waveshaper` processing function).
6. **Testing:** Verify that the non-linear processing does not cause excessive aliasing (consider if oversampling is needed, though ZLEqualizer might already have an oversampling mechanism). Check performance using SIMD.
7. ~~**Expansion:** Add more complex shapes (Foldback, Asymmetric, Convex) referencing standard transfer functions.~~ (Done: Base shapes added, but can be further refined).

## 4. Notes on DSP Aliasing
Non-linear waveshaping generates higher-order harmonics which can bounce back from the Nyquist frequency as aliasing. Since this is per-band, multiple saturation stages in series can compound this issue. We should investigate if the existing oversampling module (`source/dsp/over_sample`) can be leveraged around the non-linear stages or if it's already wrapping the entire EQ chain.
