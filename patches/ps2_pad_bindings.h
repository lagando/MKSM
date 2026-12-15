#pragma once
// Which host button and keys press each PS2 button (and push the left stick): the Graphics window's "Controles" tab
// changes them, mksm.ini keeps them (player 1: PS2X_PAD_<ini>=<raylib gamepad button>, PS2X_TECLA_<ini>=<key>[,<key>];
// player 2: PS2X_PAD2_<ini>, PS2X_TECLA2_<ini>). Which device each player uses: MKSM_DISP_J1 / MKSM_DISP_J2 (PadDevice).
// Only ps2_pad.cpp and ps2_runtime.cpp include this (never ps2_runtime.h).
#include <cstdint>

struct PadBinding
{
    uint16_t bit;        // the PS2 button's bit in the pad data
    const char *name;    // shown in the menu
    const char *iniName; // PS2X_PAD_<iniName>, PS2X_TECLA_<iniName>
    int gamepad;         // raylib GAMEPAD_BUTTON_*, 0 = none
    int key, key2;       // raylib KEY_*, 0 = none
    uint8_t stick = 0;   // bit 0: pushes the left stick instead (1 up, 2 down, 3 left, 4 right); MKSM walks with the stick
};

constexpr int kPadBindingCount = 20;
// Written only from the window thread while the Graphics window is open, when the game reads no pad
// (g_gfxBlockInput), so the game thread never reads a binding while it changes.
PadBinding *padBindings(int player = 0); // the current ones (player 0 or 1), read from the environment on first use
const PadBinding *padBindingDefaults(int player = 0); // the built-in ones (player 2 has its own keys)

// Device of each player (R3 window, "Controles"): 0 automatic (player 1: keyboard + controller 1; player 2: controller
// 2), 1 keyboard, 2 controller 1, 3 controller 2. With the keyboard on player 1 and a single controller on player 2, two
// can play with one controller.
constexpr int kPadDeviceChoices = 4;
struct PadDevice
{
    bool keyboard;
    int gamepad; // raylib gamepad index, -1 = none
};
int &padDeviceChoice(int player);   // read from MKSM_DISP_J<n> on first use
PadDevice padDevice(int player);
const char *padDeviceName(int choice); // Portuguese, through tr() where it is drawn
