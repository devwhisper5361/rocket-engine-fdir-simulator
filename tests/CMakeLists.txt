# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
)
set(FETCHCONTENT_QUIET FALSE)
FetchContent_MakeAvailable(googletest)

# Collect all source files
add_executable(unit_tests
    src/test_TelemetryBuffer.cpp
    src/test_ChamberPressureSensor.cpp
    src/test_TurbopumpSensor.cpp
    ${CMAKE_SOURCE_DIR}/src/components/controller/EngineController.cpp
    ${CMAKE_SOURCE_DIR}/src/components/Component.cpp
    ${CMAKE_SOURCE_DIR}/src/components/FaultInjectingComponent.cpp
    ${CMAKE_SOURCE_DIR}/src/components/pressure/ChamberPressureSensor.cpp
    ${CMAKE_SOURCE_DIR}/src/components/turbopump/TurbopumpSensor.cpp
)

# Include headers from src/ and tests/src/
target_include_directories(unit_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/tests/src
)

# Link with GoogleTest and pthread
target_link_libraries(unit_tests
    gtest_main
    pthread
    depsLib
)

target_compile_definitions(unit_tests PRIVATE UNIT_TEST)

# Discover GoogleTest tests
include(GoogleTest)
gtest_discover_tests(unit_tests)
