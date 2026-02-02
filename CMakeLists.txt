cmake_minimum_required(VERSION 3.10)
project(drogon_boilerplate CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find Drogon (which includes jsoncpp)
find_package(Drogon CONFIG REQUIRED)

# Find yaml-cpp library manually
find_library(YAML_CPP_LIBRARY 
    NAMES yaml-cpp libyaml-cpp
    PATHS /opt/homebrew/lib /usr/local/lib
    REQUIRED
)
find_path(YAML_CPP_INCLUDE_DIR
    NAMES yaml-cpp/yaml.h
    PATHS /opt/homebrew/include /usr/local/include
    REQUIRED
)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/src)
include_directories(${YAML_CPP_INCLUDE_DIR})

# Source files
file(GLOB_RECURSE SOURCES
    src/*.cc
    src/*.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link libraries (Drogon already includes jsoncpp)
target_link_libraries(${PROJECT_NAME} PRIVATE Drogon::Drogon ${YAML_CPP_LIBRARY})

# Set output directory to project root
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
)

# Installation
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
