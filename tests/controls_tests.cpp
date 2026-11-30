// Controller layouts: every game x layout must match MCC's own rules (no button doing two
// jobs in the same situation), and the website's layouts / button changes must land right.
#include "test_util.h"

#include "ringchief/ControllerLayouts.h"
#include "ringchief/ProfileV5.h"

using namespace RingChief;
using namespace RingChief::Controls;
using namespace testutil;

namespace {
    unsigned char At(const CGamepadMapping& m, int a) { return static_cast<unsigned char>(m.actions[a]); }
    const int LT = 0, RT = 1, DUp = 2, Back = 7, LS = 8, RS = 9, LB = 10, RB = 11, A = 12, B = 13, X = 14;

    std::string Describe(const std::vector<Clash>& clashes) {
        std::string s;
        for (auto& c : clashes) s += std::string(ButtonName(c.button)) + ": " + ActionName(c.a) + " + " + ActionName(c.b) + "; ";
        return s;
    }

    // Website mapping (website numbering) -> MCC numbering, as ParseV5 does.
    CGamepadMapping FromWebsite(const json& web) {
        CGamepadMapping m{};
        for (size_t i = 0; i < web.size(); i++) {
            size_t to = WebActionToMcc(i);
            if (to < 66) m.actions[to] = static_cast<CGamepadMapping::eButton>(web[i].get<int>());
        }
        return m;
    }
}

TEST_SUITE("controls") {

TEST_CASE("every game and layout: no button does two jobs in the same situation") {
    for (int g = 0; g < kGameCount; g++)
        for (int l = 0; l < kLayoutCount; l++) {
            CAPTURE(std::string(GameName(g)));
            CAPTURE(std::string(LayoutName(l)));
            CGamepadMapping m{};
            BuildLayout(m, g, l, NoOverrides());
            auto clashes = Clashes(m, g);
            CHECK_MESSAGE(clashes.empty(), Describe(clashes));
        }
}

TEST_CASE("every game and layout: the core actions all have a button") {
    for (int g = 0; g < kGameCount; g++)
        for (int l = 0; l < kLayoutCount; l++) {
            CAPTURE(std::string(GameName(g)));
            CAPTURE(std::string(LayoutName(l)));
            CGamepadMapping m{};
            BuildLayout(m, g, l, NoOverrides());
            for (int a : {Jump, Action_, Reload, ChangeWeapon, Melee, ThrowGrenade, Fire, Crouch, Zoom, Scoreboard, VehicleSecondary}) {
                CAPTURE(ActionName(a));
                CHECK(At(m, a) < 16);
            }
            CHECK(At(m, Fire) == RT);
            CHECK(At(m, Scoreboard) == Back);
        }
}

TEST_CASE("actions a game doesn't have are unbound, not Left Trigger") {
    CGamepadMapping m{};
    BuildLayout(m, Halo3, 2, NoOverrides());
    CHECK(At(m, Sprint) == kUnbound);          // no sprint in Halo 3
    CHECK(At(m, 11) == kUnbound);              // keyboard-only zoom in/out
    BuildLayout(m, Halo1, 0, NoOverrides());
    CHECK(At(m, Equipment) == kUnbound);       // no equipment in CE
    CHECK(At(m, BansheeBomb) == kUnbound);
    int on_lt = 0;
    for (int a = 0; a < kActionCount; a++) on_lt += At(m, a) == LT;
    CHECK(on_lt <= 3);                          // grenade, vehicle secondary (+ nothing else in CE)
}

TEST_CASE("in a vehicle, Left Trigger does at most one thing (the vehicle's secondary: boost / horn)") {
    for (int g = 0; g < kGameCount; g++)
        for (int l = 0; l < kLayoutCount; l++) {
            CAPTURE(std::string(GameName(g)));
            CAPTURE(std::string(LayoutName(l)));
            CGamepadMapping m{};
            BuildLayout(m, g, l, NoOverrides());
            CHECK(At(m, VehicleSecondary) < 16);   // LT everywhere except CE Zoom & Shoot (RB, LT is zoom)
            for (int a = 0; a < kActionCount; a++) {
                if (a == VehicleSecondary || At(m, a) != LT) continue;
                CAPTURE(ActionName(a));
                bool used_in_vehicle = (ContextOf(g, a) & InVehicle) && !(ContextOf(g, a) & KeyboardOnly);
                CHECK_FALSE(used_in_vehicle);
            }
        }
}

TEST_CASE("Halo CE walks with the D-pad (its move actions are gamepad actions), never with LT") {
    CGamepadMapping m{};
    BuildLayout(m, Halo1, 0, NoOverrides());
    CHECK(At(m, MoveForward) == DUp);
    CHECK(At(m, MoveBackward) == 3);
    CHECK(At(m, MoveLeft) == 4);
    CHECK(At(m, MoveRight) == 5);
}

TEST_CASE("Zoom & Shoot matches MCC in Halo 3 (Scoreboard on Back, equipment on LB, zoom on LT)") {
    CGamepadMapping m{};
    BuildLayout(m, Halo3, 2, NoOverrides());
    CHECK(At(m, Zoom) == LT);
    CHECK(At(m, Scoreboard) == Back);
    CHECK(At(m, Equipment) == LB);
    CHECK(At(m, ThrowGrenade) == RB);
    CHECK(At(m, Melee) == RS);
    CHECK(At(m, Crouch) == B);
    CHECK(At(m, BansheeBomb) == B);
    CHECK(At(m, VehicleTrick1) == A);
    CHECK(At(m, UseLeftWeapon) == LT);         // dual wielding replaces zoom
}

TEST_CASE("Halo 4 has sprint; Universal Default puts it on LB") {
    CGamepadMapping m{};
    BuildLayout(m, Halo4, 0, NoOverrides());
    CHECK(At(m, Sprint) == LB);
    BuildLayout(m, Halo4, 2, NoOverrides());
    CHECK(At(m, Sprint) == LS);
}

TEST_CASE("the mod's copy of the website layouts matches the website") {
    json f = Fixture("control-layouts.json");   // exported from the website's catalog
    REQUIRE(f["layouts"].size() == kLayoutCount);
    for (auto& l : f["layouts"]) {
        int id = l["id"].get<int>();
        CAPTURE(id);
        // An unchanged website layout means no overrides at all.
        Overrides o = OverridesFromWebsite(FromWebsite(l["mapping"]), id);
        for (int a = 0; a < kActionCount; a++) {
            CAPTURE(ActionName(a));
            CHECK(o[a] == kUnbound);
        }
    }
}

TEST_CASE("a button changed on the website moves only that action, in every game, without clashes") {
    json f = Fixture("control-layouts.json");
    json web = f["layouts"][2]["mapping"];   // Zoom & Shoot
    web[5] = B;                              // Melee: RS -> B (where Crouch lives)
    CGamepadMapping custom = FromWebsite(web);
    Overrides o = OverridesFromWebsite(custom, 2);
    CHECK(o[Melee] == B);
    int changed = 0;
    for (auto b : o) changed += b != kUnbound;
    CHECK(changed == 1);
    for (int g = 0; g < kGameCount; g++) {
        CAPTURE(std::string(GameName(g)));
        CGamepadMapping m{};
        BuildLayout(m, g, 2, o);
        CHECK(At(m, Melee) == B);
        CHECK(At(m, Crouch) == RS);          // swapped onto the freed button
        auto clashes = Clashes(m, g);
        CHECK_MESSAGE(clashes.empty(), Describe(clashes));
    }
}

TEST_CASE("random website button changes never leave a clash") {
    json f = Fixture("control-layouts.json");
    unsigned seed = 1234;
    auto rnd = [&] { seed = seed * 1103515245 + 12345; return (seed >> 16) & 0x7fff; };
    std::vector<int> shown = f["shownActions"].get<std::vector<int>>();
    for (int round = 0; round < 300; round++) {
        int layout = rnd() % kLayoutCount;
        json web = f["layouts"][layout]["mapping"];
        for (int k = 0; k < 3; k++) web[shown[rnd() % shown.size()]] = static_cast<int>(rnd() % 16);
        Overrides o = OverridesFromWebsite(FromWebsite(web), layout);
        for (int g = 0; g < kGameCount; g++) {
            CAPTURE(round);
            CAPTURE(std::string(GameName(g)));
            CGamepadMapping m{};
            BuildLayout(m, g, layout, o);
            auto clashes = Clashes(m, g);
            CHECK_MESSAGE(clashes.empty(), Describe(clashes));
        }
    }
}

TEST_CASE("unknown game ids (menus) fall back to Halo 3's table") {
    CGamepadMapping a{}, b{};
    BuildLayout(a, -1, 0, NoOverrides());
    BuildLayout(b, Halo3, 0, NoOverrides());
    CHECK(std::memcmp(&a, &b, sizeof(a)) == 0);
}

}
