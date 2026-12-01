cmake_minimum_required(VERSION 3.20)

find_package(SFML COMPONENTS Window System CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)

add_executable(GreenTriangle
    "GreenTriangle.cpp"
    "GreenTriangle.h"
)

file(COPY shaders DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

set_property(
    TARGET GreenTriangle
    PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)

target_compile_features(GreenTriangle PRIVATE cxx_std_20)

target_link_libraries(GreenTriangle PRIVATE
    SFML::Window
    SFML::System
    glad::glad
)