#pragma once

#include "alchemy/led/panel.h"

namespace paradox_palette {

// Page 1 ("who is" tone generator): Deep Turquoise-Cyan (VaR) / Burnt Vermilion (RnD)
constexpr alchemy::LedPanel::Rgb kPageVarIndicator = {
    0x00, 0x74, 0x98}; // Deep Turquoise-Cyan (Page 1 VaR / B1 / B2 Top / BottomPip)
constexpr alchemy::LedPanel::Rgb kPageRndIndicator = {
    0xE8, 0x16, 0x02}; // Burnt Vermilion (Page 1 RnD / B2 Bottom / BottomPip)
constexpr alchemy::LedPanel::Rgb kPageReverbIndicator = {
    0x88, 0x20, 0xFF}; // Electric Violet ("here?" Reverb)

// Page 1 Ring Colors
constexpr alchemy::LedPanel::Rgb kVarColor     = kPageVarIndicator;
constexpr alchemy::LedPanel::Rgb kRndHalo      = {0xD8, 0x14, 0x02}; // Deep Burnt Vermilion
constexpr alchemy::LedPanel::Rgb kVoiceScatter = {0xFF, 0x48, 0x08}; // Bright Vermilion-Orange
constexpr alchemy::LedPanel::Rgb kReseedSpark  = {0xFF, 0xA0, 0x48}; // Warm Amber-Peach

// Button 3 Modal Preset Save/Load Palette (K1-K4 16-slot grid, K5/K6, B3 LEDs)
constexpr alchemy::LedPanel::Rgb kPresetSlotDim = {
    0x24, 0x24, 0x28}; // Dim neutral white (~15%, unselected slot)
constexpr alchemy::LedPanel::Rgb kPresetSlotLoaded = {
    0x00, 0xB8, 0x7C}; // Emerald-Cyan (currently loaded slot)
constexpr alchemy::LedPanel::Rgb kPresetLoadColor = {
    0xFF, 0xD0, 0x40}; // Warm Gold (Load cursor, K6 right halo, B3 Bottom)
constexpr alchemy::LedPanel::Rgb kPresetSaveColor = {
    0xFF, 0x38, 0x08}; // Ember Red-Orange (Save cursor, K6 left halo, B3 Top)
constexpr alchemy::LedPanel::Rgb kPresetConfirmFlash = {
    0xFF, 0xFF, 0xE8}; // Bright White-Gold (Load/Save commit confirmation)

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
