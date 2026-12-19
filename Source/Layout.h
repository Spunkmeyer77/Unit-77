// Diode 77 - Transistor Labs. Where everything sits on the panel, in pixels of the 2544 x 992 panel image
// (Assets/panel.jpg, made by tools/compose_panel_mock.py --panel). The editor scales it all together.
#pragma once

namespace layout
{
constexpr float kPanelW = 2544.0f, kPanelH = 992.0f;

struct P { float x, y; };

// keys: centre and the key cap's width on the panel
constexpr P kRow1[8] = { {147,618}, {317,618}, {488,618}, {655,618}, {822,618}, {988,618}, {1155,618}, {1322,618} };
constexpr P kRow2[8] = { {147,800}, {317,800}, {488,800}, {655,800}, {822,800}, {988,800}, {1155,800}, {1322,800} };
constexpr float kRowKeyW = 104;
// FUNC SET, GROUP A B C, CHAIN I II, BASIC
constexpr P kRightTop[7] = { {1497,616}, {1662,616}, {1804,616}, {1947,616}, {2115,616}, {2252,616}, {2412,616} };
constexpr float kRightTopW = 86;
// CHAIN WRITE, STEP DOWN, STEP UP, D.C., D.S., START/STOP
constexpr P kRightBot[6] = { {1508,811}, {1676,818}, {1847,818}, {2039,816}, {2198,810}, {2397,818} };
constexpr float kRightBotW = 118, kStartW = 140;

constexpr P kTempoKnob { 1272, 233 }, kVolumeKnob { 2365, 233 };
constexpr float kKnobW = 176;

constexpr float kFaderX[7] = { 1527, 1624, 1721, 1818, 1914, 2010, 2107 };
constexpr float kFaderTop = 168, kFaderBottom = 328, kFaderCapW = 66;   // cap centre travel

constexpr P kModeSwitch { 993, 167 }, kEditSwitch { 993, 302 };
constexpr float kSwitchTravel = 37;   // nub centre from the slot centre, left or right

constexpr P kLedTempo { 918, 101 }, kLedRecord { 1146, 101 };   // the LED windows (52 x 22)

// LCD glass (inside the silver frame), the LIGHT button, the version print
constexpr float kLcdX = 137, kLcdY = 130, kLcdW = 661, kLcdH = 147;
constexpr P kLightButton { 156, 323 };
constexpr float kLightW = 50, kLightH = 34;
constexpr P kLockButton { 330, 323 }, kMetroButton { 500, 323 };   // same size as LIGHT
constexpr P kVersion { 790, 330 };

// the fader area (EDIT SOUND shows the sound knobs here) and the logo (About window)
constexpr float kFaderAreaX = 1434, kFaderAreaY = 96, kFaderAreaW = 774, kFaderAreaH = 272;
constexpr float kLogoX = 60, kLogoY = 378, kLogoW = 400, kLogoH = 76;
}
