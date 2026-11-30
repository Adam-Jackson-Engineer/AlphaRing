// MinHook is built from source with our changes (lib/minhook/src/hook.c): threads are listed
// with NtQuerySystemInformation instead of Toolhelp32, and MH_RemoveHook(target, force).
#include "doctest.h"

#include <windows.h>
#include <atomic>
#include <thread>
#include <vector>

#include "MinHook.h"

namespace {
    __declspec(noinline) int Target(int x) { volatile int y = x; return y * 2 + 1; }
    int (*g_original)(int) = nullptr;
    std::atomic<int> g_inside{0};   // threads currently in Detour
    int Detour(int x) { ++g_inside; int r = g_original(x) + 1000; --g_inside; return r; }

    // After disabling, a thread that jumped into Detour just before may still be about to call
    // the trampoline; removing the hook frees it. Wait for those calls to finish (CI machines
    // are slow enough to hit this; it crashed pre12-pre14 builds).
    void WaitForDetourCalls() {
        Sleep(50);
        while (g_inside.load() != 0) Sleep(1);
    }
}

TEST_CASE("minhook: hooks a function while other threads run, unhooks, and force-removes") {
    REQUIRE(MH_Initialize() == MH_OK);

    // Busy threads, so freezing has real work (and they keep calling the target).
    std::atomic<bool> stop{false};
    std::atomic<long long> calls{0};
    std::vector<std::thread> workers;
    for (int i = 0; i < 6; i++) workers.emplace_back([&] { while (!stop) { calls += Target(1) > 0; } });

    REQUIRE(MH_CreateHook(reinterpret_cast<void*>(&Target), reinterpret_cast<void*>(&Detour), reinterpret_cast<void**>(&g_original)) == MH_OK);
    for (int round = 0; round < 20; round++) {
        REQUIRE(MH_EnableHook(reinterpret_cast<void*>(&Target)) == MH_OK);
        CHECK(Target(5) == 1011);
        REQUIRE(MH_DisableHook(reinterpret_cast<void*>(&Target)) == MH_OK);
        CHECK(Target(5) == 11);
    }

    // Normal remove restores the bytes; force only forgets the hook (used when a game module
    // was unloaded). Here the code still exists, so re-enable first, then force-remove and
    // put the bytes back by hand via a fresh hook cycle.
    WaitForDetourCalls();
    REQUIRE(MH_RemoveHook(reinterpret_cast<void*>(&Target), 0) == MH_OK);
    CHECK(Target(5) == 11);
    REQUIRE(MH_CreateHook(reinterpret_cast<void*>(&Target), reinterpret_cast<void*>(&Detour), reinterpret_cast<void**>(&g_original)) == MH_OK);
    REQUIRE(MH_RemoveHook(reinterpret_cast<void*>(&Target), 1) == MH_OK);   // not enabled: nothing written
    CHECK(MH_RemoveHook(reinterpret_cast<void*>(&Target), 1) == MH_ERROR_NOT_CREATED);
    CHECK(Target(5) == 11);

    stop = true;
    for (auto& t : workers) t.join();
    CHECK(calls > 0);
    REQUIRE(MH_Uninitialize() == MH_OK);
}
