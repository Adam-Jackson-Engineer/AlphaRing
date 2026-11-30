#include "CGameManager.h"

#include "common.h"

#include "./mcc.h"
#include "global/Global.h"
#include "input/Input.h"
#include "CGameGlobal.h"
#include "CUserProfileJson.h"
#include "ringchief/ControllerLayouts.h"
#include <cstring>

void CGameManager::set_vibration(CGameManager *self, DWORD dwUserIndex, XINPUT_VIBRATION *pVibration) {
    CInputDevice* p_device;
    auto p_setting = AlphaRing::Global::MCC::Splitscreen();

    if (!p_setting->b_override) {
        ppOriginal.set_vibration(self, dwUserIndex, pVibration);
        return;
    }

    if (dwUserIndex >= p_setting->player_count)
        return;

    if (pVibration == nullptr || (p_device = get_controller(dwUserIndex)) == nullptr)
        return;

    AlphaRing::Input::SetState(p_device->input_user, pVibration);
}

bool CGameManager::get_xbox_user_id(CGameManager *self, __int64 *pId, wchar_t *pName, int size, int index) {
    auto p_setting = AlphaRing::Global::MCC::Splitscreen();
    auto p_profile = get_profile(index);

    // If splitscreen is off, use original for everything
    if (!p_setting->b_override)
        return ppOriginal.get_xbox_user_id(self, pId, pName, size, index);

    // For Player 0 (index 0):
    if (!index) {
        // Always get original result first (for Xbox User ID authentication)
        bool result = ppOriginal.get_xbox_user_id(self, pId, pName, size, index);

        // If profile override is enabled, override the name with our custom name
        if (p_setting->b_override_profile && pName && p_profile->name[0]) {
            String::wstrcpy(pName, p_profile->name, size >> 1);
        }
        return result;
    }

    // For other players (index 1-3):
    if (index >= p_setting->player_count)
        return false;

    if (pId)
        *pId = p_profile->id;

    if (pName)
        String::wstrcpy(pName, p_profile->name, size >> 1);

    return true;
}

bool CGameManager::get_key_state(CGameManager *self, DWORD index, input_data_t *p_input) {
    bool result;
    LARGE_INTEGER qpc;
    float delta_time = 0;
    CInputDevice* p_device;

    auto p_profile = AlphaRing::Global::MCC::Splitscreen();
    auto device_manager = DeviceManager();
    auto p_global = AlphaRing::Global::Global();

    memset(p_input, 0, sizeof(input_data_t));

    if (p_global->show_imgui) {
        if (p_global->pause_game_on_menu_shown)
            return false;
        else if (p_global->disable_input_on_menu_shown)
            return true;
    }

    if (!p_profile->b_override)
        return ppOriginal.get_key_state(self, index, p_input);

    if (index >= p_profile->player_count)
        return false;

    if (p_profile->b_player0_use_km && !index) {
        p_device = device_manager->p_input_device[4];
        device_manager->table->update_state(device_manager, 0, 0, false);
        QueryPerformanceCounter(&qpc);
        auto v1 = qpc.QuadPart - device_manager->qpc.QuadPart;
        auto v2 = device_manager->qpc.QuadPart - qpc.QuadPart;
        delta_time = fminf(fmaxf(MCC::DeltaTime(v1 >= v2 ? v2 : v1) * 1000.0,0.1), 1000.0);
        device_manager->qpc = qpc;
    } else {
        if ((p_device = get_controller(index)) == nullptr)
            return true;

        AlphaRing::Input::GetXInputGetState(p_device->input_user, &p_device->state);
    }

    result = p_device
            ->p_method_table
            ->set_state(p_device, delta_time, p_input);

    p_device
            ->p_method_table
            ->check(p_device);

    return result;
}

CUserProfile* CGameManager::get_player_profile(CGameManager *self, __int64 xid)  {
    auto index = get_index(xid);
    auto p_setting = AlphaRing::Global::MCC::Splitscreen();

    // If splitscreen is disabled, use original MCC profile
    if (!p_setting->b_override)
        return ppOriginal.get_player_profile(self, xid);

    // FIX: Always use custom profile for slot 0 (Player 1) when splitscreen is enabled
    // This ensures Player 1's armor/settings apply correctly
    // For other slots: only use original if b_override_profile is false AND b_use_player0_profile is true
    if (!p_setting->b_override_profile && index && p_setting->b_use_player0_profile)
        return ppOriginal.get_player_profile(self, get_xuid(0));

    // If using Player 0's profile for all players
    if (p_setting->b_use_player0_profile)
        return &get_profile(0)->profile;

    // Each player uses their own custom profile
    return &get_profile(get_index(xid))->profile;
}

// Layouts differ per game: rebuild a slot's buttons the first time the running game asks
// for them (and after a game switch). Slots with a hand-set mapping (layout -1) are kept.
static CGamepadMapping* LayoutForCurrentGame(CGameManager::Profile_t* p) {
    if (p->layout >= 0) {
        auto* g = GameGlobal();
        int game = g ? static_cast<int>(g->current_game) : -1;
        if (p->layout_game != game) {
            RingChief::Controls::Overrides o;
            memcpy(o.data(), p->layout_overrides, o.size());
            RingChief::Controls::BuildLayout(p->mapping, game, p->layout, o);
            p->layout_game = game;
            LOG_INFO("[CONTROLS] {}: {} for {}", MCC::Splitscreen::wstring_to_utf8(p->name),
                     RingChief::Controls::LayoutName(p->layout), RingChief::Controls::GameName(game));
        }
    }
    return &p->mapping;
}

CGamepadMapping* CGameManager::retrive_gamepad_mapping(CGameManager *self, __int64 xid) {
    auto index = get_index(xid);
    auto p_setting = AlphaRing::Global::MCC::Splitscreen();

    if (!p_setting->b_override)
        return ppOriginal.retrive_gamepad_mapping(self, xid);

    // FIX: Same as get_player_profile - always use custom for slot 0
    if (!p_setting->b_override_profile && index && p_setting->b_use_player0_profile)
        return ppOriginal.retrive_gamepad_mapping(self, get_xuid(0));

    if (p_setting->b_use_player0_profile)
        return LayoutForCurrentGame(get_profile(0));

    return LayoutForCurrentGame(get_profile(get_index(xid)));
}
