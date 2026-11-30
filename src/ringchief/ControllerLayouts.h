#pragma once
// Controller layouts: the button table Ring Chief gives MCC for each player, per game.
//
// MCC defines every layout as data (<MCC>/Data/BuiltInData/<Game>Controller.json): a full
// table per game plus per-layout changes, and rules for which actions may share a button
// (only ones used in different situations - on foot vs in a vehicle - or listed as
// "friends"). tools/gen_controller_layouts.py turns those files into
// ControllerLayoutsData.inc, so each game gets exactly MCC's own layout.
//
// Indices are MCC's own action order (66 actions). Button 0 is Left Trigger; MCC's
// "no button" is 0xFF. (Filling the table with 0 used to put every unset action on LT.)
// The website numbers actions without MCC's #11/#12; see ProfileV5.h WebActionToMcc.
// Research and sources: docs/controls/ in the RingChief repo.
#include <array>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

#include "mcc/CGamepadMapping.h"

namespace RingChief::Controls {
    using json = nlohmann::json;

    enum Action : int {
        Jump = 0, SwitchGrenades = 1, Action_ = 2, Reload = 3, ChangeWeapon = 4,
        Melee = 5, Flashlight = 6, ThrowGrenade = 7, Fire = 8, Crouch = 9,
        Zoom = 10, SwapReloadLeft = 13, Sprint = 14, BansheeBomb = 15,
        MoveForward = 16, MoveBackward = 17, MoveLeft = 18, MoveRight = 19,
        Scoreboard = 20, VehicleTrick1 = 21, VehicleTrick2 = 22, Equipment = 23,
        VehicleSecondary = 24, UseLeftWeapon = 49, ReloadLeft = 55, PreviousGrenade = 56,
        RaiseHornet = 62, LowerHornet = 63, NextGrenade = 65,
        kActionCount = 66
    };

    // CGameGlobal::eGame order.
    enum Game : int { Halo1 = 0, Halo2 = 1, Halo3 = 2, Halo4 = 3, Halo2A = 4, Halo3ODST = 5, HaloReach = 6, kGameCount = 7 };

    // Situations an action works in (MCC's ButtonActionExclusivity).
    enum Context : unsigned char {
        OnFoot = 1, InVehicle = 2, DualWielding = 4, InEditor = 8, Theater = 16, FreeCam = 32, Respawning = 64,
        KeyboardOnly = 128
    };

    constexpr unsigned char kUnbound = 0xFF;
    constexpr int kLayoutCount = 6;   // website layout ids 0-5

    using Overrides = std::array<unsigned char, kActionCount>;   // kUnbound = keep the layout's button
    Overrides NoOverrides();

    std::string ActionName(int index);   // "Action 11" for unnamed ones
    const char* ButtonName(int button);  // "Left Trigger" ... "Y", "none" for unbound
    const char* LayoutName(int layout);  // "Universal Default (Recon)" ...
    const char* GameName(int game);      // "Halo 3" ...; unknown games read as Halo 3
    const char* MccBuild();              // MCC build the tables came from

    // Situations `action` works in for `game` (Context bits); 0 = the game doesn't use it.
    unsigned char ContextOf(int game, int action);
    // MCC allows these two on one button in the same situation.
    bool Friends(int game, int a, int b);

    // MCC's own table for `layout` in `game` (no overrides). Unknown layout -> layout 0.
    void MccLayout(CGamepadMapping& out, int game, int layout);

    // The player's own changes made on the website: the actions in `custom` (a full website
    // mapping converted to MCC numbering) that differ from the website's table for `layout`.
    Overrides OverridesFromWebsite(const CGamepadMapping& custom, int layout);

    // The finished table: MCC's layout for `game`, then the player's overrides. An override
    // that lands on a button another action already uses in the same situation swaps the
    // two, so no button ever does two jobs at once.
    void BuildLayout(CGamepadMapping& out, int game, int layout, const Overrides& overrides);

    // Two actions on one button that MCC would not allow (same situation, not friends).
    struct Clash { int button; int a; int b; };
    std::vector<Clash> Clashes(const CGamepadMapping& mapping, int game);

    // For the overlay's "Save buttons to file": every action `game` uses with its button and
    // situations, and the clashes.
    json NamedMapping(const CGamepadMapping& mapping, int game);
    json ClashesJson(const CGamepadMapping& mapping, int game);
}
