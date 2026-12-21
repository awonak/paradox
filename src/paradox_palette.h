#pragma once

#include "alchemy/led/color.h"

namespace paradox_palette {

/* ── Core Palette (4 Chromatic RGB Hues + Neutral White) ──────────────────── */

constexpr alchemy::Rgb kCoreVar     = {0x00, 0x74, 0x98}; // Deep Turquoise-Cyan (Page 1 VaR)
constexpr alchemy::Rgb kCoreRnd     = {0xE8, 0x16, 0x02}; // Burnt Vermilion (Page 1 RnD)
constexpr alchemy::Rgb kCoreReverb  = {0x88, 0x20, 0xFF}; // Electric Violet (Page 2 "here?")
constexpr alchemy::Rgb kCoreAccent  = {0xFF, 0xD0, 0x40}; // Warm Gold (Presets / Utility)
constexpr alchemy::Rgb kCoreNeutral = {0xFF, 0xFF, 0xFF}; // Pure White (Neutral Feedback)

/* ── Derived Semantic Colors (Compile-Time Accents via alchemy::Hsv) ──────── */

// Page & layer indicators
constexpr alchemy::Rgb kPageVarIndicator    = kCoreVar;
constexpr alchemy::Rgb kPageRndIndicator    = kCoreRnd;
constexpr alchemy::Rgb kPageReverbIndicator = kCoreReverb;

// Page 1 ("who is") ring colors
constexpr alchemy::Rgb kVarColor = kCoreVar;
constexpr alchemy::Rgb kRndHalo =
    alchemy::Hsv::FromRgb(kCoreRnd).WithV(0.85f).ToRgb();
constexpr alchemy::Rgb kVoiceScatter =
    alchemy::Hsv::FromRgb(kCoreRnd).Shift(+10.f, -0.02f, +0.09f).ToRgb(); // Bright Vermilion-Orange
constexpr alchemy::Rgb kReseedSpark =
    alchemy::Hsv::FromRgb(kCoreRnd).Shift(+24.f, -0.27f, +0.09f).ToRgb(); // Warm Amber-Peach

// Shared Mod Bus inverse glow & Preset overlay accents
constexpr alchemy::Rgb kModBusGlow =
    alchemy::Hsv::FromRgb(kCoreNeutral).WithV(0.66f).ToRgb(); // Neutral White (luminance-matched)
constexpr alchemy::Rgb kSnapshotFlash = kCoreAccent;          // Warm Gold
constexpr alchemy::Rgb kPresetSaveHold =
    alchemy::Hsv::FromRgb(kCoreRnd).Shift(+11.f, -0.05f, +0.09f).ToRgb(); // Ember Orange
constexpr alchemy::Rgb kPresetSaveDone =
    alchemy::Hsv::FromRgb(kCoreAccent).WithSV(0.09f, 1.00f).ToRgb(); // Bright White-Gold

// Uncaught turning ghost pip (cool-white subtly tinted toward VaR)
constexpr alchemy::Rgb kGhostPip =
    alchemy::Hsv::FromRgb(kCoreVar).WithSV(0.12f, 0.80f).ToRgb();

// Page 2 ("here?" Reverb) ring colors
constexpr alchemy::Rgb kKnobReverb = kCoreReverb;
constexpr alchemy::Rgb kAsymPos    = kCoreReverb;
constexpr alchemy::Rgb kAsymNeg    = kCoreReverb;
constexpr alchemy::Rgb kAsymCenter =
    alchemy::Hsv::FromRgb(kCoreReverb).WithSV(0.50f, 0.44f).ToRgb(); // Muted Violet Center

} // namespace paradox_palette
