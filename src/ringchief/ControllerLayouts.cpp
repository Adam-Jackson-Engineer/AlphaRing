#include "ControllerLayouts.h"

#include <cstring>

namespace RingChief::Controls {

    namespace {
#include "ControllerLayoutsData.inc"

        // MCC's enum names for the 66 actions (GameAbstractButton_*), in plain words.
        const std::array<const char*, kActionCount> kActionNames = {
            "Jump", "Switch Grenade", "Action", "Reload", "Switch Weapon",
            "Melee", "Flashlight", "Throw Grenade", "Fire", "Crouch",
            "Zoom", "Zoom In (keyboard)", "Zoom Out (keyboard)", "Swap Weapon (dual wield)", "Sprint",
            "Banshee Bomb", "Move Forward", "Move Backward", "Strafe Left", "Strafe Right",
            "Scoreboard", "Vehicle Trick 1", "Vehicle Trick 2", "Equipment / Armor Ability", "Vehicle Secondary (boost)",
            "Forge: Raise", "Forge: Lower", "Forge: Grab", "Forge: Boost", "Forge: Precision",
            "Forge: Delete", "Forge: Create", "Forge: Tools", "Forge: Play/Edit", "Forge: Zoom",
            "Forge: Rotate Lock", "Theater: Panel", "Theater: Interface", "Theater: 1st/3rd Person", "Theater: Camera Focus",
            "Theater: Jump Forward", "Theater: Jump Back", "Theater: Pause/Play", "Theater: Speed Up", "Theater: Free Camera",
            "Theater: Camera Boost", "Theater: Panning", "Theater: Camera Up", "Theater: Camera Down", "Fire Left Weapon",
            "Theater: Zoom", "Forge: Rotation Axes", "Forge: Duplicate", "Forge: Lock", "Forge: Reset",
            "Reload Left Weapon", "Previous Grenade", "Special Action", "Loadout Menu", "Waypoint",
            "Waypoint (alt)", "Ping / Push to Talk", "Hornet Up", "Hornet Down", "Flashlight (alt)",
            "Next Grenade",
        };
        const std::array<const char*, 16> kButtonNames = {
            "Left Trigger", "Right Trigger", "Dpad Up", "Dpad Down", "Dpad Left", "Dpad Right",
            "Start", "Back", "Left Stick Click", "Right Stick Click", "Left Bumper", "Right Bumper",
            "A", "B", "X", "Y",
        };
        const std::array<const char*, kLayoutCount> kLayoutNames = {
            "Universal Default (Recon)", "Universal Reclaimer", "Universal Zoom & Shoot",
            "Universal Bump & Jump", "Universal Green Thumbs", "Universal Infinite",
        };
        const std::array<const char*, kGameCount> kGameNames = {
            "Halo CE", "Halo 2", "Halo 3", "Halo 4", "Halo 2 Anniversary MP", "Halo 3 ODST", "Halo Reach",
        };

        // The website's layout tables (catalog/controls.json), for the actions the website
        // shows, in MCC numbering. A saved website mapping is this plus the player's changes.
        const std::array<int, 16> kWebsiteShown = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13, 14, 20, 23, 49};
        const unsigned char kWebsiteLayouts[kLayoutCount][16] = {
            {12, 10, 11, 11, 15, 13, 2, 0, 1, 8, 9, 10, 10, 7, 14, 0},   // Default (Recon)
            {12, 5, 14, 14, 15, 11, 2, 0, 1, 13, 9, 8, 8, 7, 10, 0},     // Reclaimer
            {12, 5, 14, 14, 15, 9, 2, 11, 1, 13, 0, 8, 8, 7, 10, 0},     // Zoom & Shoot
            {10, 5, 13, 13, 15, 11, 2, 0, 1, 8, 9, 12, 12, 7, 14, 0},    // Bump & Jump
            {12, 5, 14, 14, 15, 9, 2, 0, 1, 13, 11, 8, 8, 7, 10, 0},     // Green Thumbs
            {12, 5, 14, 14, 15, 9, 2, 10, 1, 13, 0, 8, 8, 7, 11, 0},     // Infinite
        };

        int GameIndex(int game) { return (game >= 0 && game < kGameCount) ? game : Halo3; }
        int LayoutIndex(int layout) { return (layout >= 0 && layout < kLayoutCount) ? layout : 0; }

        bool GamepadAction(int game, int a) {
            unsigned char c = kContexts[game][a];
            return c != 0 && !(c & KeyboardOnly);
        }
        bool Collide(int game, int a, int b) {
            return GamepadAction(game, a) && GamepadAction(game, b) &&
                   (kContexts[game][a] & kContexts[game][b] & 0x7F) && !Friends(game, a, b);
        }
    }

    Overrides NoOverrides() { Overrides o; o.fill(kUnbound); return o; }

    std::string ActionName(int index) {
        if (index < 0 || index >= kActionCount) return "?";
        return kActionNames[index];
    }
    const char* ButtonName(int button) { return (button >= 0 && button < 16) ? kButtonNames[button] : "none"; }
    const char* LayoutName(int layout) { return kLayoutNames[LayoutIndex(layout)]; }
    const char* GameName(int game) { return kGameNames[GameIndex(game)]; }
    const char* MccBuild() { return kMccBuild; }

    unsigned char ContextOf(int game, int action) {
        return (action >= 0 && action < kActionCount) ? kContexts[GameIndex(game)][action] : 0;
    }

    bool Friends(int game, int a, int b) {
        if (a > b) std::swap(a, b);
        if (a == b) return true;
        for (const auto& p : kFriends[GameIndex(game)]) {
            if (p[0] == 255) break;
            if (p[0] == a && p[1] == b) return true;
        }
        return false;
    }

    void MccLayout(CGamepadMapping& out, int game, int layout) {
        const auto& t = kLayouts[GameIndex(game)][LayoutIndex(layout)];
        for (int i = 0; i < kActionCount; i++) out.actions[i] = static_cast<CGamepadMapping::eButton>(t[i]);
    }

    Overrides OverridesFromWebsite(const CGamepadMapping& custom, int layout) {
        Overrides o = NoOverrides();
        const auto& base = kWebsiteLayouts[LayoutIndex(layout)];
        for (size_t k = 0; k < kWebsiteShown.size(); k++) {
            int a = kWebsiteShown[k];
            auto b = static_cast<unsigned char>(custom.actions[a]);
            if (b < 16 && b != base[k]) o[a] = b;
        }
        return o;
    }

    void BuildLayout(CGamepadMapping& out, int game, int layout, const Overrides& overrides) {
        game = GameIndex(game);
        MccLayout(out, game, layout);
        auto* t = reinterpret_cast<unsigned char*>(out.actions);
        unsigned char original[kActionCount];
        std::memcpy(original, t, kActionCount);
        bool chosen[kActionCount] = {};
        for (int a = 0; a < kActionCount; a++) {
            if (overrides[a] >= 16 || !GamepadAction(game, a)) continue;
            t[a] = overrides[a];
            chosen[a] = true;
        }
        // Repair: whenever two actions now share a button in the same situation, the player's
        // choice stays and the other action moves - to the button the player's action left,
        // else back to its own layout button, else to no button at all. (If the player put two
        // actions on one button themselves, the first one in MCC's order keeps it.)
        auto free_for = [&](int action, unsigned char button) {
            if (button >= 16) return false;
            for (int other = 0; other < kActionCount; other++)
                if (other != action && t[other] == button && Collide(game, action, other)) return false;
            return true;
        };
        for (int pass = 0; pass < kActionCount; pass++) {
            bool moved = false;
            for (int a = 0; a < kActionCount && !moved; a++)
                for (int b = a + 1; b < kActionCount && !moved; b++) {
                    if (t[a] >= 16 || t[a] != t[b] || !Collide(game, a, b)) continue;
                    int keep = (chosen[b] && !chosen[a]) ? b : a;
                    int move = keep == a ? b : a;
                    if (chosen[move] && original[move] != t[move]) chosen[move] = false;   // drop the clashing choice
                    unsigned char to = kUnbound;
                    if (chosen[keep] && free_for(move, original[keep])) to = original[keep];
                    else if (free_for(move, original[move])) to = original[move];
                    t[move] = to;
                    moved = true;
                }
            if (!moved) break;
        }
    }

    std::vector<Clash> Clashes(const CGamepadMapping& mapping, int game) {
        game = GameIndex(game);
        std::vector<Clash> out;
        const auto* t = reinterpret_cast<const unsigned char*>(mapping.actions);
        for (int a = 0; a < kActionCount; a++)
            for (int b = a + 1; b < kActionCount; b++)
                if (t[a] < 16 && t[a] == t[b] && Collide(game, a, b)) out.push_back({t[a], a, b});
        return out;
    }

    json NamedMapping(const CGamepadMapping& mapping, int game) {
        static const char* ctx[] = {"on foot", "vehicle", "dual wield", "forge", "theater", "free cam", "respawn"};
        json out = json::array();
        for (int i = 0; i < kActionCount; i++) {
            unsigned char c = ContextOf(game, i);
            if (!c || (c & KeyboardOnly)) continue;
            std::string when;
            for (int bit = 0; bit < 7; bit++)
                if (c & (1 << bit)) when += (when.empty() ? "" : ", ") + std::string(ctx[bit]);
            out.push_back({{"index", i}, {"action", ActionName(i)},
                           {"button", ButtonName(static_cast<unsigned char>(mapping.actions[i]))}, {"when", when}});
        }
        return out;
    }

    json ClashesJson(const CGamepadMapping& mapping, int game) {
        json out = json::array();
        for (const auto& c : Clashes(mapping, game))
            out.push_back(std::string(ButtonName(c.button)) + ": " + ActionName(c.a) + " + " + ActionName(c.b));
        return out;
    }

}  // namespace RingChief::Controls
