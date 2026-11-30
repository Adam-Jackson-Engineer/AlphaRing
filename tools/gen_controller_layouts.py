"""Generate src/ringchief/ControllerLayoutsData.inc from MCC's own layout files.

MCC defines every controller layout as data in
  <MCC>/Data/BuiltInData/<Game>Controller.json
(BaseGamepadMapping = the game's full table; GamepadPresets[] = overrides per layout;
ButtonActionExclusivity = when each action works: on foot, in a vehicle, ...).
This script resolves base + preset for the six layouts Ring Chief offers, per game, and
writes them as plain number tables (no MCC files are copied into the repo).

Usage: python tools/gen_controller_layouts.py "<MCC install folder>"
"""
import json
import os
import re
import sys

ACTIONS = ("Jump SwitchGrenade ActionReload Reload SwitchWeapon MeleeAttack Flashlight ThrowGrenade Fire "
           "Crouch Zoom ZoomIn ZoomOut SwapWeapon Sprint BansheeBomb MoveForward MoveBackward StrafeLeft "
           "StrafeRight ShowScores PrimaryVehicleTrick SecondaryVehicleTrick Equipment SecondaryFire LiftEditor "
           "DropEditor GrabObjectEditor BoostEditor CrouchEditor DeleteObjectEditor CreateObjectEditor "
           "OpenToolMenuEditor SwitchPlayerModeEditor ScopeZoomEditor PlayerLockForManipulationEditor "
           "ShowHidePannelTheater ShowHideInterfaceTheater ToggleFirstThirdPersonViewTheater CameraFocusTheater "
           "FastForwardTheater FastRewindTheater StopContinuePlaybackTheater PlaybackSpeedUpTheater "
           "EnterFreeCameraModeTheater MovementSpeedUpTheater PanningCameraTheater CameraMoveUpTheater "
           "CameraMoveDownTheater DualWield ZoomCameraTheater ToggleRotationAxesEditor DuplicateObjectEditor "
           "LockObjectEditor ResetOrientationEditor ReloadSecondary PreviousGrenade SpecialAction LoadoutMenu "
           "ActivateWaypoint ActivateWaypointAlt PingNavpoints RaiseHornet LowerHornet FlashlightAlt "
           "NextGrenade").split()
assert len(ACTIONS) == 66
BUTTONS = ("LeftTrigger RightTrigger DpadUp DpadDown DpadLeft DpadRight Start Back LeftThumb RightThumb "
           "LeftShoulder RightShoulder A B X Y").split()
UNBOUND = 255
CONTEXTS = ["OnFoot", "InVehicle", "DualWielding", "InEditor", "Theater", "FreeCam", "Respawning"]

# Ring Chief layout id (website 0-5) -> MCC preset name.
LAYOUTS = ["UNIDEFAULT", "UNIRECLAIMER", "UNIZOOMSHOOT", "UNIBUMPERJUMPER", "UNIGREENTHUMBS", "INFINITE"]
# CGameGlobal::eGame order.
GAMES = ["Halo1", "Halo2", "Halo3", "Halo4", "Halo2A", "Halo3ODST", "HaloReach"]

# Halo 2 Anniversary multiplayer (Halo2A) ships only a Default layout. Its engine plays like
# Halo 4 (sprint, armor abilities, melee on a bumper), so for the universal layouts it takes
# the on-foot actions and vehicle tricks from Halo 4's same layout, and keeps its own table
# for everything else (flashlight, Hornet, bomb). Without the tricks, Universal Default put
# Action and a vehicle trick both on RB. Taking the actions from classic Halo 2 instead put
# two actions on one button (Zoom & Shoot: flashlight + armor ability on LB).
H2A_FROM_HALO4 = [0, 1, 2, 3, 4, 5, 7, 8, 9, 10, 14, 20, 21, 22, 23]


def button(name):
    name = name.replace("GamepadAnalogButton", "").replace("GamepadBinaryButton", "")
    return BUTTONS.index(name) if name in BUTTONS else UNBOUND


def load(folder, game):
    text = open(os.path.join(folder, "Data", "BuiltInData", game + "Controller.json"), encoding="utf-8-sig").read()
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r",(\s*[}\]])", r"\1", text)
    return json.loads(text)


def apply(table, mapping):
    for key, value in mapping.items():
        name = key.replace("GameAbstractButton_", "")
        if name in ACTIONS:
            table[ACTIONS.index(name)] = button(value["PhysicalButton"])


def resolve(data, preset_name):
    table = [UNBOUND] * 66
    apply(table, data.get("BaseGamepadMapping", {}))
    if preset_name is None:
        return table
    for p in data.get("GamepadPresets", []):
        if p.get("Name", "").endswith("_" + preset_name):
            apply(table, p.get("GamepadMapping", {}))
            return table
    return None


def contexts(data):
    """Per action: bitmask of CONTEXTS, bit 7 = keyboard/mouse only. 0 = not used by the game."""
    out = [0] * 66
    for key, value in data.get("ButtonActionExclusivity", {}).items():
        name = key.replace("GameAbstractButton_", "")
        if name not in ACTIONS:
            continue
        mask = 0
        for flag in value.get("ExclusivityFlags", []):
            if flag in CONTEXTS:
                mask |= 1 << CONTEXTS.index(flag)
        if value.get("ControllerTypeFlags") == ["KeyboardAndMouse"]:
            mask |= 0x80
        out[ACTIONS.index(name)] = mask
    return out


def friends(data):
    """Per action: the actions MCC allows on the same button in the same situation."""
    out = [[] for _ in range(66)]
    for key, value in data.get("ButtonActionExclusivity", {}).items():
        name = key.replace("GameAbstractButton_", "")
        if name not in ACTIONS:
            continue
        for friend in value.get("FriendButtonActionFlags", []):
            friend = friend.replace("GameAbstractButton_", "")
            if friend in ACTIONS:
                out[ACTIONS.index(name)].append(ACTIONS.index(friend))
    return out


def main():
    folder = sys.argv[1]
    data = {g: load(folder, g) for g in GAMES}
    tag = open(os.path.join(folder, "build_tag.txt"), encoding="utf-8", errors="ignore").read().split()[0]
    rules = {g: data[g] if g != "Halo2A" else data["Halo4"] for g in GAMES}
    tables = {}
    for g in GAMES:
        tables[g] = []
        for name in LAYOUTS:
            if g == "Halo2A":
                t = resolve(data[g], None)
                h4 = resolve(data["Halo4"], name)
                for i in H2A_FROM_HALO4:
                    t[i] = h4[i]
            else:
                t = resolve(data[g], name)
                if t is None:
                    sys.exit(f"{g} has no {name} layout")
            tables[g].append(t)

    out = os.path.join(os.path.dirname(__file__), "..", "src", "ringchief", "ControllerLayoutsData.inc")
    with open(out, "w", newline="\n") as f:
        f.write("// GENERATED by tools/gen_controller_layouts.py from MCC's Data/BuiltInData/*Controller.json\n")
        f.write(f"// MCC build {tag}. Do not edit by hand; re-run the script after an MCC update.\n")
        f.write("// kLayouts[game][layout][action] = button (0-15), 255 = unbound.\n")
        f.write("// game: CGameGlobal::eGame order (" + ", ".join(GAMES) + ").\n")
        f.write("// layout: " + ", ".join(LAYOUTS) + ".\n")
        f.write(f'static const char* kMccBuild = "{tag}";\n')
        f.write("static const unsigned char kLayouts[7][6][66] = {\n")
        for g in GAMES:
            f.write(f"    {{  // {g}\n")
            for name, t in zip(LAYOUTS, tables[g]):
                f.write("        {" + ", ".join(str(v) for v in t) + "},  // " + name + "\n")
            f.write("    },\n")
        f.write("};\n")
        f.write("// (Halo2A has no rules of its own; it uses Halo 4's.)\n")
        f.write("// kContexts[game][action]: bit0 OnFoot, 1 InVehicle, 2 DualWielding, 3 InEditor, 4 Theater,\n")
        f.write("// 5 FreeCam, 6 Respawning, bit7 keyboard/mouse only. 0 = the game doesn't declare it.\n")
        f.write("static const unsigned char kContexts[7][66] = {\n")
        for g in GAMES:
            f.write("    {" + ", ".join(str(v) for v in contexts(rules[g])) + "},  // " + g + "\n")
        f.write("};\n")
        f.write("// kFriends[game] = {action, friend} pairs MCC allows on one button in the same situation,\n")
        f.write("// ended by {255, 255}.\n")
        f.write("static const unsigned char kFriends[7][64][2] = {\n")
        for g in GAMES:
            pairs = sorted({tuple(sorted((a, b))) for a, fs in enumerate(friends(rules[g])) for b in fs})
            assert len(pairs) < 64
            f.write("    {" + "".join("{%d, %d}, " % p for p in pairs) + "{255, 255}},  // " + g + "\n")
        f.write("};\n")
    print("wrote", os.path.normpath(out))


if __name__ == "__main__":
    main()
