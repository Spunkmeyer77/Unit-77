// Diode 77 - Transistor Labs. Where everything sits on the panel, in pixels of the 2544 x 1017 panel image
// (Assets/panel.jpg, made by tools/compose_panel_v2.py from the ChatGPT panel). The editor scales it all together.
#pragma once

namespace layout
{
constexpr float kPanelW = 2544.0f, kPanelH = 1017.0f;

struct P { float x, y; };

// keys: centre and the size the key (with its bezel) is drawn at
constexpr P kRow1[8] = { {147.5,630.9}, {315.4,630.9}, {486.0,630.9}, {655.2,630.9}, {823.2,630.9}, {989.9,630.9}, {1156.6,630.9}, {1323.3,630.9} };
constexpr P kRow2[8] = { {147.5,821.9}, {315.4,821.9}, {486.0,821.9}, {655.2,821.9}, {823.2,821.9}, {989.9,821.9}, {1156.6,821.9}, {1323.3,821.9} };
constexpr float kRowKeyW = 106.4, kRowKeyH = 92.3;
// FUNC SET, GROUP A B C, CHAIN I II, BASIC
constexpr P kRightTop[7] = { {1497.7,630.9}, {1660.5,630.9}, {1805.4,630.9}, {1949.0,630.9}, {2115.7,630.9}, {2251.6,630.9}, {2414.5,630.9} };
constexpr float kRightTopW = 93.6, kRightTopH = 92.3;
// CHAIN WRITE, STEP DOWN, STEP UP, D.C., D.S., START/STOP
constexpr P kRightBot[6] = { {1507.9,836.0}, {1674.6,836.0}, {1846.5,836.0}, {2038.8,836.0}, {2202.9,836.0}, {2400.4,836.0} };
constexpr float kRightBotW = 115.4, kRightBotH = 125.7, kStartW = 125.7;

constexpr P kTempoKnob {1270.7,252.6}, kVolumeKnob {2365.1,252.6};   // the centres of the panel's knob wells
constexpr float kKnobW = 179.5;   // a little smaller than the well, so its rim shows evenly all round

constexpr float kFaderX[7] = { 1527.8, 1625.9, 1722.7, 1818.2, 1915.7, 2011.9, 2109.3 };
constexpr float kFaderTop = 179.5, kFaderBottom = 336.0, kFaderCapW = 39.0;   // cap centre travel

constexpr P kModeSwitch {998.9,179.5}, kEditSwitch {998.9,316.7};
constexpr float kSwitchW = 112.8, kSwitchH = 41.0, kSwitchNubW = 48.7;   // the slot, and the nub's width
constexpr float kModeSwitchW = 159.0;   // MODE's slot: three positions

constexpr P kLedTempo {913.0,112.8}, kLedRecord {1148.9,112.8};   // the LED windows

// LCD glass (inside the silver frame), the LIGHT / LOCK / METRO buttons, the version print
constexpr float kLcdX = 137.2, kLcdY = 141.0, kLcdW = 660.4, kLcdH = 151.3;
constexpr P kLightButton {156.4,336.0}, kLockButton {307.7,336.0}, kMetroButton {459.0,336.0};
constexpr float kLightW = 59.0, kLightH = 26.9;
constexpr P kVersion {856.5,337.2};

// the fader area (EDIT SOUND shows the sound knobs here) and the brand (About window)
constexpr float kFaderAreaX = 1432.3, kFaderAreaY = 107.7, kFaderAreaW = 773.2, kFaderAreaH = 271.8;
constexpr float kLogoX = 70.5, kLogoY = 384.7, kLogoW = 718.1, kLogoH = 89.8;
}
