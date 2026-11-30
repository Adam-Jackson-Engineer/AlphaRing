cmake_minimum_required(VERSION 3.27)
project(alpha_ring)

set(CMAKE_CXX_STANDARD 17)

set(VERSION "1.3528.0.0")

set(WRAPPER_NAME "WTSAPI32")
set(WRAPPER_DLL_NAME "${WRAPPER_NAME}.dll")

set(LIBRARY_LIST
        minhook imgui lua spdlog tinyxml2
        utils game
        Version
        ws2_32 winhttp crypt32 shell32 ole32
)

include_directories(${CMAKE_SOURCE_DIR}/src)

# json
include_directories(${CMAKE_SOURCE_DIR}/lib/json/include)

# imgui
add_library(imgui SHARED IMPORTED)
include_directories(${CMAKE_SOURCE_DIR}/lib/imgui/inc)
set_target_properties(imgui PROPERTIES IMPORTED_IMPLIB "${CMAKE_SOURCE_DIR}/lib/imgui/lib/${CMAKE_BUILD_TYPE}/imgui.lib")

# lua
add_library(lua SHARED IMPORTED)
include_directories(${CMAKE_SOURCE_DIR}/lib/lua/inc)
set_target_properties(lua PROPERTIES IMPORTED_IMPLIB "${CMAKE_SOURCE_DIR}/lib/lua/lib/${CMAKE_BUILD_TYPE}/lua.lib")

# spdlog
add_library(spdlog SHARED IMPORTED)
include_directories(${CMAKE_SOURCE_DIR}/lib/spdlog/inc)
set_target_properties(spdlog PROPERTIES IMPORTED_IMPLIB "${CMAKE_SOURCE_DIR}/lib/spdlog/lib/${CMAKE_BUILD_TYPE}/spdlog.lib")

# tinyxml2
add_library(tinyxml2 SHARED IMPORTED)
include_directories(${CMAKE_SOURCE_DIR}/lib/tinyxml2/inc)
set_target_properties(tinyxml2 PROPERTIES IMPORTED_IMPLIB "${CMAKE_SOURCE_DIR}/lib/tinyxml2/lib/${CMAKE_BUILD_TYPE}/tinyxml2.lib")

# minhook: built from source (lib/minhook/src, MinHook 1.3.4 b428932 + AlphaRing changes:
# MH_RemoveHook(force) and thread enumeration without Toolhelp32, see hook.c)
include_directories(${CMAKE_SOURCE_DIR}/lib/minhook/inc)
add_library(minhook STATIC
        lib/minhook/src/buffer.c lib/minhook/src/hook.c lib/minhook/src/trampoline.c
        lib/minhook/src/hde/hde32.c lib/minhook/src/hde/hde64.c)
target_include_directories(minhook PRIVATE ${CMAKE_SOURCE_DIR}/lib/minhook/inc)

# utils
file(GLOB_RECURSE UTILS_SRC ${CMAKE_SOURCE_DIR}/lib/utils/src/*.cpp)
include_directories(${CMAKE_SOURCE_DIR}/lib/utils/inc)
add_library(utils ${UTILS_SRC} "lib/game/inc/1.3495.0.0/offset_groundhog.h" "lib/game/inc/1.3495.0.0/offset_halo1.h" "lib/game/inc/1.3495.0.0/offset_halo2.h" "lib/game/inc/1.3495.0.0/offset_halo3.h" "lib/game/inc/1.3495.0.0/offset_halo3odst.h" "lib/game/inc/1.3495.0.0/offset_halo4.h" "lib/game/inc/1.3495.0.0/offset_haloreach.h" "lib/game/inc/1.3495.0.0/offset_mcc.h")

# game
file(GLOB_RECURSE GAME_SRC ${CMAKE_SOURCE_DIR}/lib/game/src/*.cpp)
include_directories(${CMAKE_SOURCE_DIR}/lib/game/inc)
include_directories(${CMAKE_SOURCE_DIR}/lib/game/inc/${VERSION})
add_library(game ${GAME_SRC} "lib/game/inc/1.3495.0.0/offset_groundhog.h" "lib/game/inc/1.3495.0.0/offset_halo1.h" "lib/game/inc/1.3495.0.0/offset_halo2.h" "lib/game/inc/1.3495.0.0/offset_halo3.h" "lib/game/inc/1.3495.0.0/offset_halo3odst.h" "lib/game/inc/1.3495.0.0/offset_halo4.h" "lib/game/inc/1.3495.0.0/offset_haloreach.h" "lib/game/inc/1.3495.0.0/offset_mcc.h")

# disable warning c4996
add_definitions(-D_SILENCE_ALL_MS_EXT_DEPRECATION_WARNINGS)
add_definitions(-DIMGUI_DEFINE_MATH_OPERATORS)

add_compile_definitions(WRAPPER_DLL_NAME="${WRAPPER_DLL_NAME}")
add_compile_definitions(GAME_VERSION="${VERSION}")

file(GLOB_RECURSE CORE_SRC ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_library(${WRAPPER_NAME} SHARED ${CORE_SRC} "lib/game/inc/1.3495.0.0/offset_groundhog.h" "lib/game/inc/1.3495.0.0/offset_halo1.h" "lib/game/inc/1.3495.0.0/offset_halo2.h" "lib/game/inc/1.3495.0.0/offset_halo3.h" "lib/game/inc/1.3495.0.0/offset_halo3odst.h" "lib/game/inc/1.3495.0.0/offset_halo4.h" "lib/game/inc/1.3495.0.0/offset_haloreach.h" "lib/game/inc/1.3495.0.0/offset_mcc.h")

target_link_libraries(${WRAPPER_NAME} PUBLIC ${LIBRARY_LIST})

if (MSVC)
    target_link_options(${WRAPPER_NAME} PUBLIC /DEBUG)
else ()
    target_link_options(${WRAPPER_NAME} PUBLIC -g)
endif()

install(TARGETS ${WRAPPER_NAME} DESTINATION "${MCC_DIR}/mcc/binaries/win64")
install(DIRECTORY "${CMAKE_SOURCE_DIR}/res/" DESTINATION "${MCC_DIR}/alpha_ring")

# Ring Chief tests: the parts that don't need MCC (profile conversion, networking,
# storage), plus an end-to-end test driven by ringchief/tests/alpharing-integration.js.
option(RINGCHIEF_TESTS "Build the Ring Chief test executable" ON)
if (RINGCHIEF_TESTS)
    add_executable(ringchief_tests
            tests/main.cpp tests/ringchief_tests.cpp tests/integration_tests.cpp
            tests/storage_tests.cpp tests/profile_tests.cpp tests/locallink_tests.cpp tests/session_tests.cpp tests/minhook_tests.cpp tests/controls_tests.cpp
            src/ringchief/Http.cpp src/ringchief/WinHttpPrivate.cpp src/ringchief/LocalLink.cpp src/ringchief/ProfileV5.cpp
            src/ringchief/Session.cpp src/ringchief/Storage.cpp src/ringchief/ControllerLayouts.cpp src/mcc/CUserProfileJson.cpp)
    target_compile_definitions(ringchief_tests PRIVATE RINGCHIEF_TEST_FIXTURES="${CMAKE_SOURCE_DIR}/tests/fixtures")
    target_link_libraries(ringchief_tests PRIVATE minhook ws2_32 winhttp crypt32 shell32 ole32)
    target_compile_options(ringchief_tests PRIVATE /utf-8)
    enable_testing()
    add_test(NAME ringchief_tests COMMAND ringchief_tests)
endif()
