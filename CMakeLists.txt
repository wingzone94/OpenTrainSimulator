cmake_minimum_required(VERSION 3.20)
project(OpenTrainSimulatorCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard for standalone compatibility tests")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(OTCore STATIC
    Source/OTCore/Private/Data/OTDigest.cpp
    Source/OTCore/Private/Data/OTJson.cpp
    Source/OTCore/Private/Data/OTDataValidator.cpp
    Source/OTCore/Private/Sim/OTSimulation.cpp
    Source/OTCore/Private/Sim/OTHudModel.cpp
)

target_include_directories(OTCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/OTCore/Public
)

# Match Unreal Engine OTCore.Build.cs constraints (no exceptions, strict warnings)
if(MSVC)
    target_compile_options(OTCore PRIVATE /W4 /EHs-c-)
else()
    target_compile_options(OTCore PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions)
endif()

enable_testing()

add_executable(test_data_contract Tests/Data/test_data_contract.cpp)
target_link_libraries(test_data_contract PRIVATE OTCore)
target_compile_definitions(test_data_contract PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME N02_DataContract COMMAND test_data_contract)

add_executable(test_sim_determinism_and_events Tests/Sim/test_sim_determinism_and_events.cpp)
target_link_libraries(test_sim_determinism_and_events PRIVATE OTCore)
target_compile_definitions(test_sim_determinism_and_events PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME N03_SimDeterminismAndEvents COMMAND test_sim_determinism_and_events)

add_executable(test_hud_contract Tests/HUD/test_hud_contract.cpp)
target_link_libraries(test_hud_contract PRIVATE OTCore)
target_compile_definitions(test_hud_contract PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME N03_HudContract COMMAND test_hud_contract)

add_executable(test_m4_routes Tests/Routes/test_m4_routes.cpp)
target_link_libraries(test_m4_routes PRIVATE OTCore)
target_compile_definitions(test_m4_routes PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M4_RouteNetwork COMMAND test_m4_routes)

# Optional OTBve plugin (N08) - depends on OTCore only; OTCore has zero dependency on OTBve
option(OT_ENABLE_BVE_PLUGIN "Build optional BVE 5/6 local importer plugin" ON)
if(OT_ENABLE_BVE_PLUGIN)
    add_library(OTBve STATIC
        Plugins/OTBve/Private/OTBveSecureFs.cpp
        Plugins/OTBve/Private/OTBveImporter.cpp
    )
    target_include_directories(OTBve PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Plugins/OTBve/Public
    )
    target_link_libraries(OTBve PUBLIC OTCore)
    if(APPLE)
        target_link_libraries(OTBve PRIVATE iconv)
    elseif(WIN32)
        target_link_libraries(OTBve PRIVATE ntdll)
    endif()
    if(NOT MSVC)
        target_compile_options(OTBve PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions)
    endif()

    add_executable(test_bve_importer Tests/Bve/test_bve_importer.cpp)
    target_link_libraries(test_bve_importer PRIVATE OTBve OTCore)
    add_test(NAME N08_BveImporter COMMAND test_bve_importer)
endif()

add_executable(test_through_runs Tests/Routes/test_through_runs.cpp)
target_link_libraries(test_through_runs PRIVATE OTCore)
target_compile_definitions(test_through_runs PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M5_ThroughRunsAndReplay COMMAND test_through_runs)

add_executable(test_run_session Tests/Sim/test_run_session.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_run_session PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_run_session PRIVATE OTCore)
target_compile_definitions(test_run_session PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M5_RunSession COMMAND test_run_session)

add_executable(test_auto_drive Tests/Sim/test_auto_drive.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_auto_drive PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_auto_drive PRIVATE OTCore)
target_compile_definitions(test_auto_drive PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M6_AutoDrive COMMAND test_auto_drive)

if(OT_ENABLE_BVE_PLUGIN)
    add_executable(test_bve_limits Tests/Bve/test_limits.cpp)
    target_link_libraries(test_bve_limits PRIVATE OTBve)
    add_test(NAME M5_BveLimits COMMAND test_bve_limits)
endif()

add_executable(test_detach Tests/Routes/test_detach.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_detach PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_detach PRIVATE OTCore)
target_compile_definitions(test_detach PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M8_KisarazuDetach COMMAND test_detach)

add_executable(test_cab Tests/Sim/test_cab.cpp)
target_include_directories(test_cab PRIVATE Source/OTGame/Private/Drive Source/OTCore/Public)
add_test(NAME M5_CabControls COMMAND test_cab)
add_executable(test_fleet Tests/Sim/test_fleet.cpp)
target_include_directories(test_fleet PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_fleet PRIVATE OTCore)
target_compile_definitions(test_fleet PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M6_FleetAndHud COMMAND test_fleet)
add_executable(test_traffic Tests/Sim/test_traffic.cpp)
target_include_directories(test_traffic PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_traffic PRIVATE OTCore)
target_compile_definitions(test_traffic PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M6_OpposingTraffic COMMAND test_traffic)
add_executable(test_alignment Tests/Routes/test_alignment.cpp)
target_include_directories(test_alignment PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_alignment PRIVATE OTCore)
target_compile_definitions(test_alignment PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M6_CabRideAlignment COMMAND test_alignment)
add_executable(test_traction_audio Tests/Routes/test_traction_audio.cpp)
target_include_directories(test_traction_audio PRIVATE Source/OTGame/Private/Drive)
add_test(NAME M6_TractionAudio COMMAND test_traction_audio)
add_executable(test_departure_board Tests/Routes/test_departure_board.cpp)
target_include_directories(test_departure_board PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_departure_board PRIVATE OTCore)
target_compile_definitions(test_departure_board PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME M6_DepartureBoard COMMAND test_departure_board)

add_executable(test_tokyo Tests/Routes/test_tokyo.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_tokyo PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_tokyo PRIVATE OTCore)
target_compile_definitions(test_tokyo PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME Tokyo_Local COMMAND test_tokyo)

add_executable(test_graphics Tests/Benchmark/test_graphics.cpp)
target_include_directories(test_graphics PRIVATE Source/OTGame/Private)
add_test(NAME P02_PresentationBudgets COMMAND test_graphics)
add_executable(test_station_travel Tests/Sim/test_station_travel.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_station_travel PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_station_travel PRIVATE OTCore)
target_compile_definitions(test_station_travel PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME P02_StationTravel COMMAND test_station_travel)
add_executable(test_area Tests/Routes/test_area.cpp)
target_include_directories(test_area PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_area PRIVATE OTCore)
target_compile_definitions(test_area PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME P02_AreaMap COMMAND test_area)
add_executable(test_announcements Tests/Routes/test_announcements.cpp)
target_include_directories(test_announcements PRIVATE Source/OTGame/Private/Drive)
add_test(NAME P03_Announcements COMMAND test_announcements)
add_executable(test_chiba Tests/Routes/test_chiba.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_chiba PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_chiba PRIVATE OTCore)
target_compile_definitions(test_chiba PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME P03_KurihamaChiba COMMAND test_chiba)
add_executable(test_course Tests/Benchmark/test_course.cpp Source/OTGame/Private/Drive/RunSession.cpp)
target_include_directories(test_course PRIVATE Source/OTGame/Private/Drive)
target_link_libraries(test_course PRIVATE OTCore)
target_compile_definitions(test_course PRIVATE OT_REPO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME P02_BenchmarkCourse COMMAND test_course)
