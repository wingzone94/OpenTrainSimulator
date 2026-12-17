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
