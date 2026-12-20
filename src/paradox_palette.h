#pragma once

#include "alchemy/led/color.h"

namespace paradox_palette {

/* ── Core Palette (4 Chromatic Hues + Neutral White) ──────────────────────── */

constexpr auto kCoreVar     = alchemy::Hsv::Deg(194.f, 1.00f, 0.60f); // Deep Turquoise-Cyan (Page 1 VaR)
constexpr auto kCoreRnd     = alchemy::Hsv::Deg(  5.f, 0.99f, 0.91f); // Burnt Vermilion (Page 1 RnD)
constexpr auto kCoreReverb  = alchemy::Hsv::Deg(268.f, 0.88f, 1.00f); // Electric Violet (Page 2 "here?")
constexpr auto kCoreAccent  = alchemy::Hsv::Deg( 45.f, 0.75f, 1.00f); // Warm Gold (Presets / Utility)
constexpr auto kCoreNeutral = alchemy::Hsv::Deg(  0.f, 0.00f, 1.00f); // Pure White (Neutral Feedback)

/* ── Derived Semantic Colors (Compile-Time RGB from Core HSV) ─────────────── */

// Page & layer indicators
constexpr alchemy::Rgb kPageVarIndicator    = kCoreVar.ToRgb();
constexpr alchemy::Rgb kPageRndIndicator    = kCoreRnd.ToRgb();
constexpr alchemy::Rgb kPageReverbIndicator = kCoreReverb.ToRgb();

// Page 1 ("who is") ring colors
constexpr alchemy::Rgb kVarColor     = kPageVarIndicator;
constexpr alchemy::Rgb kRndHalo      = kCoreRnd.WithV(0.85f).ToRgb();
constexpr alchemy::Rgb kVoiceScatter = kCoreRnd.Shift(+10.f, -0.02f, +0.09f).ToRgb(); // Bright Vermilion-Orange
constexpr alchemy::Rgb kReseedSpark  = kCoreRnd.Shift(+24.f, -0.27f, +0.09f).ToRgb(); // Warm Amber-Peach

// Shared Mod Bus inverse glow & Preset overlay accents
constexpr alchemy::Rgb kModBusGlow     = kCoreNeutral.WithV(0.66f).ToRgb();            // Neutral White (luminance-matched)
constexpr alchemy::Rgb kSnapshotFlash  = kCoreAccent.ToRgb();                          // Warm Gold
constexpr alchemy::Rgb kPresetSaveHold = kCoreRnd.Shift(+11.f, -0.05f, +0.09f).ToRgb(); // Ember Orange
constexpr alchemy::Rgb kPresetSaveDone = kCoreAccent.WithSV(0.09f, 1.00f).ToRgb();     // Bright White-Gold

// Uncaught turning ghost pip (cool-white subtly tinted toward VaR)
constexpr alchemy::Rgb kGhostPip = kCoreVar.WithSV(0.12f, 0.80f).ToRgb();

// Page 2 ("here?" Reverb) ring colors
constexpr alchemy::Rgb kKnobReverb = kPageReverbIndicator;
constexpr alchemy::Rgb kAsymPos    = kKnobReverb;
constexpr alchemy::Rgb kAsymNeg    = kKnobReverb;
constexpr alchemy::Rgb kAsymCenter = kCoreReverb.WithSV(0.50f, 0.44f).ToRgb(); // Muted Violet Center

} // namespace paradox_palette
