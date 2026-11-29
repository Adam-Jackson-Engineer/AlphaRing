#pragma once
// Glue between the Ring Chief session and MCC: owns the Session, implements GameAdapter
// with ProfileManager / CGameManager, and draws the Ring Chief overlay window.
namespace RingChief {
    class Session;
}

namespace RingChief::Game {
    void Initialize();                  // once, from Splitscreen::Initialize
    void Tick();                        // every frame, overlay visible or not
    void Shutdown();

    void DrawWindow(bool* open);        // the "Ring Chief" ImGui window
    void DrawMenuStatus();              // compact status in the main menu bar
    bool WantsAttention();              // true until the player logs in or picks offline

    void ReloadProfiles();              // re-push the group's profiles into ProfileManager
    void ReportMatchEnd(int match_epoch);
    void SlotsChanged();                // a slot's profile was picked in the overlay

    // Player count / AlphaRing on-off. Use this instead of writing the settings directly:
    // during a match it asks first (DrawSplitGuard), and it allows one change per few seconds,
    // because changing these mid-match or in quick succession can crash Halo.
    void RequestSplitChange(int players, bool enabled);
    double SplitChangeWait();           // seconds until another change is allowed (0 = now)
    void DrawSplitGuard();              // every overlay frame: the "Change during a match?" box

    Session* Get();
}
