cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "-Wall -Werror -Wno-error=deprecated-declarations -Wextra -Wpedantic")

# Set project info.
project(fsw_sim VERSION 0.1.0)

# clear logs
file(GLOB LOGS_CONTENTS "${CMAKE_SOURCE_DIR}/results/logs/*")
if(LOGS_CONTENTS)
    file(REMOVE_RECURSE ${LOGS_CONTENTS})
endif()

# Clear plots
file(GLOB PLOTS_CONTENTS "${CMAKE_SOURCE_DIR}/results/plots/*")
if(PLOTS_CONTENTS)
    file(REMOVE_RECURSE ${PLOTS_CONTENTS})
endif()

# Add project directories
add_subdirectory(deps)
add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
