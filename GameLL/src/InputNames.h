#pragma once
#include <string>

// Readable names for inputs in binding_config.cfg and in the controls legend.
//
// A binding is "<Name> <event>:<code> [<event>:<code> ...]". Both parts accept a
// number (SFML's value) or a name:
//   events: KeyDown KeyUp MouseDown MouseUp PadDown PadUp Wheel
//           Key Mouse (held: fire every frame while down)
//   keys:   A..Z  Num0..Num9  F1..F15  Space Enter Escape Tab Backspace LCtrl RCtrl
//           LShift RShift LAlt RAlt Up Down Left Right ... (see InputNames.cpp)
//   mouse:  Left Right Middle X1 X2
//   pad:    A B X Y LB RB Back Start LS RS   (Xbox layout as SFML reports it)
namespace InputNames {
    enum class Device { Keyboard, Mouse, Pad, None };

    // SFML event type number for a name or number; -1 if unknown.
    int EventFromName(const std::string &i_name);

    // Which device an event type's code refers to.
    Device DeviceOfEvent(int i_event);

    // Code for a name or number on that device; -1 if unknown.
    int CodeFromName(Device i_device, const std::string &i_name);

    // Display name for a code, e.g. "Left Ctrl", "Right mouse", "Pad Y".
    std::string DisplayName(Device i_device, int i_code);
}
