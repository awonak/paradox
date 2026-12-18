#pragma once

#include "alchemy/led/panel.h"

namespace paradox_palette {

// Page 1 ("who is" tone generator): Deep Turquoise-Cyan (VaR) / Burnt Vermilion (RnD)
constexpr alchemy::LedPanel::Rgb kPageVarIndicator = {
    0x00, 0x74, 0x98}; // Deep Turquoise-Cyan (Page 1 VaR / B1 / B3 Top / BottomPip)
constexpr alchemy::LedPanel::Rgb kPageRndIndicator = {
    0xE8, 0x16, 0x02}; // Burnt Vermilion (Page 1 RnD / B3 Bottom / BottomPip)
constexpr alchemy::LedPanel::Rgb kPageReverbIndicator = {
    0x88, 0x20, 0xFF}; // Electric Violet ("here?" Reverb)

// Page 1 Ring Colors
constexpr alchemy::LedPanel::Rgb kVarColor     = kPageVarIndicator;
constexpr alchemy::LedPanel::Rgb kRndHalo      = {0xD8, 0x14, 0x02}; // Deep Burnt Vermilion
constexpr alchemy::LedPanel::Rgb kVoiceScatter = {0xFF, 0x48, 0x08}; // Bright Vermilion-Orange
constexpr alchemy::LedPanel::Rgb kReseedSpark  = {0xFF, 0xA0, 0x48}; // Warm Amber-Peach

// Button 2 Shared Mod Bus inverse glow & Preset Slot Cycle / Save Overlay Accents
constexpr alchemy::LedPanel::Rgb kModBusGlow = {
    0xA8, 0xA8, 0xA8}; // Neutral White (B2 inverse feedback, luminance-matched)
constexpr alchemy::LedPanel::Rgb kSnapshotFlash = {
    0xFF, 0xD0, 0x40}; // Warm Gold (slot load / segment readout)
constexpr alchemy::LedPanel::Rgb kPresetSaveHold = {
    0xFF, 0x50, 0x10}; // Ember Orange (B2 hold save charge)
constexpr alchemy::LedPanel::Rgb kPresetSaveDone = {
    0xFF, 0xFF, 0xE8}; // Bright White-Gold (save commit flash)

// Uncaught turning ghost pip
constexpr alchemy::LedPanel::Rgb kGhostPip = {
    0xB8, 0xB8, 0xCC}; // Dim cool-white uncaught turning ghost pip

// Page 2 ("here?" Reverb) Knob Ring Colors
constexpr alchemy::LedPanel::Rgb kKnobReverb = {
    0x88, 0x20, 0xFF}; // Electric Violet / Ultraviolet
constexpr alchemy::LedPanel::Rgb kAsymPos    = kKnobReverb;
constexpr alchemy::LedPanel::Rgb kAsymNeg    = kKnobReverb;
constexpr alchemy::LedPanel::Rgb kAsymCenter = {0x50, 0x38,
                                                0x70}; // Neutral Violet Center

} // namespace paradox_palette
