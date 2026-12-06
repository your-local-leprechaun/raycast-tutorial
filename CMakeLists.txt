cmake_minimum_required(VERSION 3.28)
project(OpenGLTemplate LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # makes IntelliSense accurate

# Download and build SFML automatically
include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2            # check github.com/SFML/SFML/releases for the latest 3.x
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# glad (OpenGL function loader)
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)

# Your game — add new .cpp files to this list
add_executable(app
    src/main.cpp
    src/engine.cpp)
target_link_libraries(app PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio glad)

# Build and launch in one step:  cmake --build build --target run
add_custom_target(run
    COMMAND app
    DEPENDS app
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    USES_TERMINAL)
