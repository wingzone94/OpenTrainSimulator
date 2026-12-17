cmake_minimum_required(VERSION 3.20)
project(OpenTrainSimulatorCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(OTCore STATIC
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
    endif()
    if(NOT MSVC)
        target_compile_options(OTBve PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions)
    endif()

    add_executable(test_bve_importer Tests/Bve/test_bve_importer.cpp)
    target_link_libraries(test_bve_importer PRIVATE OTBve OTCore)
    add_test(NAME N08_BveImporter COMMAND test_bve_importer)
endif()

# Godot 4 GDExtension shared library linking OTCore (+ optional OTBve)
option(OT_ENABLE_GODOT_EXT "Build Godot 4 GDExtension bridge library" ON)
if(OT_ENABLE_GODOT_EXT)
    add_library(OTGodotExt SHARED
        GodotExtension/src/ot_godot_ext.cpp
    )
    target_include_directories(OTGodotExt PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/GodotExtension/include
    )
    target_link_libraries(OTGodotExt PRIVATE OTCore OTBve)
    if(NOT MSVC)
        target_compile_options(OTGodotExt PRIVATE -Wall -Wextra -fno-exceptions)
    endif()
    set_target_properties(OTGodotExt PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/GodotProject/bin"
    )
endif()
