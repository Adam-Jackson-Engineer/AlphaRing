#include "CGamepadMapping.h"
#include "CGameEngine.h"

static std::array<const char*, 16> button_names {
        "Left Trigger","Right Trigger",
        "Dpad Up","Dpad Down","Dpad Left","Dpad Right",
        "Start","Back",
        "Left Thumb","Right Thumb",
        "Left Shoulder","Right Shoulder",
        "A","B","X","Y"
};

// MCC's GameAbstractButton order (names checked against MCC-Win64-Shipping.exe, Nov 2026;
// see docs/controls/MCC-INTERNALS.md in the RingChief repo).
static std::array<const char*, 66> action_names {
        "Jump",
        "Switch Grenades 1",
        "Action",
        "Reload Right Weapon",
        "Change Weapon",
        "Melee",
        "Toggle Flashlight",
        "Throw Grenade",
        "Use Right Weapon",
        "Crouch",
        "Player Zoom",
        "Zoom In (keyboard only)",
        "Zoom Out (keyboard only)",
        "Swap/Reload Left Weapon",
        "Sprint",
        "Banshee Bomb",
        "Player Move Forward", // H1A
        "Player Move Backward", // H1A
        "Player Move Left", // H1A
        "Player Move Right", // H1A
        "Multiplayer Scoreboard",
        "Vehicle Trick 1",
        "Vehicle Trick 2",
        "Use Equipment",
        "Vehicle Secondary (boost, LT)",
        "Editor Ascend",
        "Editor Descend",
        "Drop/Pickup",
        "Thrust",
        "Precision Mode",
        "Delete",
        "Object Options",
        "Tools",
        "Play/Edit",
        "Editor Zoom",
        "Rotate",
        "TOGGLE PANEL",
        "TOGGLE INTERFACE",
        "TOGGLE FIRST/THIRD PERSON",
        "CAMERA RESET",
        "JUMP FORWARD",
        "JUMP BACK",
        "PAUSE/RESUME PLAYBACK",
        "FAST FORWARD",
        "TOGGLE FREECAM",
        "THEATER CAMERA BOOST",
        "THEATER PANNING",
        "THEATER ASCEND",
        "THEATER DESCEND",
        "Use Left Weapon",
        "Theater Zoom",
        "Toggle Rotation Axes",
        "Duplicate",
        "Lock",
        "Reset",
        "Reload Left Weapon",
        "Previous Grenade",
        "Special Action",
        "Open Loadouts Menu",
        "Toggle Display Waypoint Markers",
        "Toggle Display Waypoint Markers Alternative",
        "Ping / Push to Talk",
        "Hornet Up",
        "Hornet Down",
        "Flashlight (alt, CE/H2)",
        "Next Grenade",
};

const std::array<const char *, 16>* CGamepadMapping::ButtonNames() {return &button_names;}

const std::array<const char *, 66>* CGamepadMapping::ActionNames() {return &action_names;}

#include <imgui.h>
#include <cstdio>

bool CGamepadMapping::ImGuiContext() {
    char buffer[10];
    bool result = false;

    for (int i = 0; i < action_names.size(); ++i) {
        auto name = action_names.at(i);
        if (name == nullptr) {
            sprintf(buffer, "Button %d", i);
            name = buffer;
        }

        ImGui::PushItemWidth(200);
        int value = actions[i];
        if (ImGui::Combo(name, &value, button_names.data(), button_names.size())) {
            actions[i] = static_cast<CGamepadMapping::eButton>(value);
            result = true;
        }
        ImGui::PopItemWidth();
    }

    if (result) {
        auto p_engine = GameEngine();
        if (p_engine) p_engine->load_setting();
    }
    return result;
}
