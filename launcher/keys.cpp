// keys.cpp -- the game's keys, their names and the "Press new key" prompt.
#include "keys.h"

#include <wx/button.h>
#include <wx/dialog.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <algorithm>

#include "settings.h"

namespace keys {

const Action ACTIONS[] = {
    {"elevator_down", "Elevator: nose down", 0x48, FLYING},
    {"elevator_up", "Elevator: nose up", 0x50, FLYING},
    {"aileron_left", "Ailerons left", 0x4B, FLYING},
    {"aileron_right", "Ailerons right", 0x4D, FLYING},
    {"rudder_left", "Rudder left", 0x52, FLYING},
    {"rudder_right", "Rudder right", 0x4E, FLYING},
    {"centre", "Centre ailerons and rudder", 0x4C, FLYING},
    {"trim_down", "Elevator trim down", 0x47, FLYING},
    {"trim_up", "Elevator trim up", 0x4F, FLYING},
    {"brakes", "Brakes", 0x34, FLYING},
    {"gear", "Landing gear", 0x22, FLYING},
    {"slew_bank", "Slew: bank", 0x49, FLYING},
    {"slew_turn", "Slew: turn", 0x51, FLYING},
    {"throttle_full", "Full throttle", 0x3C, ENGINE},
    {"throttle_up", "Throttle up", 0x3E, ENGINE},
    {"throttle_up_small", "Throttle up a little", 0x40, ENGINE},
    {"throttle_down", "Throttle down", 0x42, ENGINE},
    {"throttle_cut", "Cut the throttle", 0x44, ENGINE},
    {"flaps_up", "Flaps up", 0x3B, ENGINE},
    {"flaps_10", "Flaps 10\xC2\xB0", 0x3D, ENGINE},
    {"flaps_20", "Flaps 20\xC2\xB0", 0x3F, ENGINE},
    {"flaps_30", "Flaps 30\xC2\xB0", 0x41, ENGINE},
    {"flaps_40", "Flaps 40\xC2\xB0", 0x43, ENGINE},
    {"carb_heat", "Carburettor heat", 0x23, ENGINE},
    {"lights", "Lights", 0x26, ENGINE},
    {"heading_gyro", "Set the heading gyro", 0x20, RADIOS},
    {"altimeter", "Reset the altimeter", 0x1E, RADIOS},
    {"com", "COM frequency", 0x2E, RADIOS},
    {"nav", "NAV frequency", 0x31, RADIOS},
    {"obi", "OBI course", 0x2F, RADIOS},
    {"transponder", "Transponder", 0x14, RADIOS},
    {"decrease", "Decrease (radios, radar zoom)", 0x0C, RADIOS},
    {"increase", "Increase (radios, radar zoom)", 0x0D, RADIOS},
    {"guns", "War mode: guns", 0x39, GAME},
    {"bomb", "War mode: bomb", 0x2D, GAME},
    {"war_status", "War mode: status line", 0x11, GAME},
    {"pause", "Pause", 0x19, GAME},
    {"restart", "Restart the flight", 0x37, GAME},
};
const int ACTION_COUNT = static_cast<int>(sizeof ACTIONS / sizeof ACTIONS[0]);

const char* const GROUP_TITLES[GROUP_COUNT] = {"Flying", "Throttle, flaps and engine", "Instruments and radios",
                                               "War mode and game"};

const FixedKey FIXED[] = {
    {"1 - 5, 0", "magnetos"},
    {"Esc", "the editor (values typed as they are)"},
    {"Enter", "next field in the editor"},
    {"Num Lock", "radar view on / off"},
    {"Left Shift + keypad", "view direction (the keypad keys)"},
    {"Scroll Lock", "radar off, view direction"},
    {"Alt", "slew: level the aircraft"},
    {"Tab", "picture position"},
    {"Ctrl+Alt+Del", "back to the start-up menus"},
    {"F11", "sharp / composite / RGB"},
    {"F12, Ctrl+F12", "speed, memory dump"},
};
const int FIXED_COUNT = static_cast<int>(sizeof FIXED / sizeof FIXED[0]);

namespace {

const char* const SECTION = "Keys";

// Names of the XT make codes the game is sent (the arrows and the six keys above them share the keypad's).
const char* const NAMES[0x54] = {
    nullptr, "Esc", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "Backspace", "Tab",
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "Enter", "Ctrl", "A", "S",
    "D", "F", "G", "H", "J", "K", "L", ";", "'", "`", "Shift", "\\", "Z", "X", "C", "V",
    "B", "N", "M", ",", ".", "/", "Right Shift", "Keypad *", "Alt", "Space", "Caps Lock", "F1", "F2", "F3",
    "F4", "F5", "F6", "F7", "F8", "F9", "F10", "Num Lock", "Scroll Lock", "Keypad 7 / Home", "Keypad 8 / Up",
    "Keypad 9 / Page Up", "Keypad -", "Keypad 4 / Left", "Keypad 5", "Keypad 6 / Right", "Keypad +",
    "Keypad 1 / End", "Keypad 2 / Down", "Keypad 3 / Page Down", "Keypad 0 / Insert", "Keypad . / Delete",
};

const char* BaseName(int key) { return key > 0 && key < 0x54 ? NAMES[key] : nullptr; }

// Why `key` can't be given to an action, or empty if it can.
wxString Reserved(int key) {
    switch (key) {
    case 0x1D: case 0x2A: case 0x36: case 0x38:
        return "Shift, Ctrl and Alt can't be used.";
    case 0x3A: case 0x45: case 0x46:
        return "The lock keys keep their job (radar, view direction).";
    case 0x01: return "Esc keeps its job in the game (the editor).";
    case 0x0F: return "Tab keeps its job in the game.";
    case 0x1C: return "Enter keeps its job in the game (the editor).";
    case 0x57: case 0x58: return "F11 and F12 are the port's own keys.";
    default: break;
    }
    if ((key >= 0x02 && key <= 0x06) || key == 0x0B) return "1 - 5 and 0 keep their job: magnetos.";
    return wxString();
}

// The XT key of a key press, 0 if the game can't be sent it, -1 for a modifier alone. Keys held with
// Shift, Ctrl or Alt get SHIFTED (the game reads keys alone).
const int SHIFTED = 0x1000;

int FromEvent(const wxKeyEvent& event) {
    switch (event.GetKeyCode()) {
    case WXK_SHIFT: case WXK_CONTROL: case WXK_ALT: case WXK_WINDOWS_LEFT: case WXK_WINDOWS_RIGHT:
    case WXK_WINDOWS_MENU:
#ifdef __WXOSX__
    case WXK_RAW_CONTROL:
#endif
        return -1;
    case WXK_PAUSE: case WXK_PRINT: case WXK_SNAPSHOT:
        return 0;
    case WXK_NUMLOCK:
        return 0x45;
    case WXK_F11:
        return 0x57;
    case WXK_F12:
        return 0x58;
    default:
        break;
    }
    int key = 0;
#ifdef __WXMSW__
    // The scan code and the extended-key flag of WM_KEYDOWN. The extended keys the game is sent are the
    // arrows and the six above them (the keypad's codes) and Keypad Enter (Enter).
    const wxUint32 flags = event.GetRawKeyFlags();
    const int code = static_cast<int>((flags >> 16) & 0xFF);
    if ((flags >> 24) & 1)
        key = code == 0x1C || (code >= 0x47 && code <= 0x53 && code != 0x4A && code != 0x4C && code != 0x4E) ? code : 0;
    else
        key = code;
#elif defined(__WXGTK__)
    // X keycodes are Linux evdev codes + 8; those below 0x54 are the XT codes.
    const int evdev = static_cast<int>(event.GetRawKeyFlags()) - 8;
    switch (evdev) {
    case 96: key = 0x1C; break;   // Keypad Enter
    case 102: key = 0x47; break;  // Home
    case 103: key = 0x48; break;  // Up
    case 104: key = 0x49; break;  // Page Up
    case 105: key = 0x4B; break;  // Left
    case 106: key = 0x4D; break;  // Right
    case 107: key = 0x4F; break;  // End
    case 108: key = 0x50; break;  // Down
    case 109: key = 0x51; break;  // Page Down
    case 110: key = 0x52; break;  // Insert
    case 111: key = 0x53; break;  // Delete
    default: key = evdev > 0 && evdev < 0x54 ? evdev : 0; break;
    }
#endif
    if (!BaseName(key)) return 0;
    if (event.ShiftDown() || event.ControlDown() || event.AltDown()) key |= SHIFTED;
    return key;
}

}  // namespace

Bindings Defaults() {
    Bindings b;
    for (int i = 0; i < ACTION_COUNT; ++i) b.push_back(ACTIONS[i].def);
    return b;
}

Bindings Load() {
    Bindings b;
    for (int i = 0; i < ACTION_COUNT; ++i) {
        const int key = settings::GetInt(SECTION, ACTIONS[i].name, ACTIONS[i].def);
        b.push_back(key == 0 || (BaseName(key) && Reserved(key).empty()) ? key : ACTIONS[i].def);
    }
    return b;
}

void Save(const Bindings& bindings) {
    for (int i = 0; i < ACTION_COUNT; ++i) settings::SetInt(SECTION, ACTIONS[i].name, bindings[i]);
}

wxString Name(int key) {
    const char* base = BaseName(key);
    return base ? wxString(base) : wxString("(none)");
}

wxString Label(int action) { return wxString::FromUTF8(ACTIONS[action].label); }

wxString Argument(const Bindings& bindings) {
    wxString arg;
    for (int i = 0; i < ACTION_COUNT; ++i) {
        if (bindings[i] == ACTIONS[i].def) continue;
        if (!arg.empty()) arg += ",";
        arg += wxString::Format("%s=0x%X", ACTIONS[i].name, bindings[i]);
    }
    return arg;
}

int AskKey(wxWindow* parent, const wxString& action) {
    wxDialog dialog(parent, wxID_ANY, "Press new key");
    const int pad = dialog.FromDIP(12);
    auto* all = new wxBoxSizer(wxVERTICAL);
    auto* prompt = new wxStaticText(&dialog, wxID_ANY, "Press the new key for " + action + ".");
    prompt->SetFont(dialog.GetFont().Bold());
    all->Add(prompt, 0, wxLEFT | wxRIGHT | wxTOP, pad);
    auto* hint = new wxStaticText(&dialog, wxID_ANY, "A key on its own, without Shift, Ctrl or Alt. Esc cancels.");
    all->Add(hint, 0, wxLEFT | wxRIGHT | wxTOP, dialog.FromDIP(6));
    auto* problem = new wxStaticText(&dialog, wxID_ANY, wxEmptyString);
    problem->SetForegroundColour(*wxRED);
    all->Add(problem, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, dialog.FromDIP(6));

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* none = new wxButton(&dialog, wxID_ANY, "&No key");
    none->SetToolTip("Leave this action without a key.");
    buttons->Add(none);
    buttons->AddStretchSpacer();
    buttons->Add(new wxButton(&dialog, wxID_CANCEL));
    all->Add(buttons, 0, wxEXPAND | wxALL, pad);

    int result = -1;
    none->Bind(wxEVT_BUTTON, [&](wxCommandEvent&) {
        result = 0;
        dialog.EndModal(wxID_OK);
    });
    // Every key comes here first, before the buttons or the dialog could act on it.
    dialog.Bind(wxEVT_CHAR_HOOK, [&](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_ESCAPE && !event.HasAnyModifiers()) {
            dialog.EndModal(wxID_CANCEL);
            return;
        }
        int key = FromEvent(event);
        if (key < 0) return;  // a modifier alone: wait for the key
        wxString why;
        if (key == 0)
            why = "The game can't use that key.";
        else if (key & SHIFTED)
            why = "The game reads keys on their own: press it without Shift, Ctrl or Alt.";
        else
            why = Reserved(key);
        if (!why.empty()) {
            key &= ~SHIFTED;
            const wxString name = key == 0x57 ? wxString("F11") : key == 0x58 ? wxString("F12") : Name(key);
            problem->SetLabel((key ? name + ": " : wxString()) + why);
            dialog.Layout();
            dialog.Fit();
            return;
        }
        result = key;
        dialog.EndModal(wxID_OK);
    });

    dialog.SetSizerAndFit(all);
    dialog.SetSize(wxSize(std::max(dialog.GetSize().x, dialog.FromDIP(380)), -1));
    dialog.CentreOnParent();
    dialog.ShowModal();
    return result;
}

}  // namespace keys
