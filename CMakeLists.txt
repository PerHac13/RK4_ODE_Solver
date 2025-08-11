cmake_minimum_required(VERSION 3.20)
project(RK4SolverGUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Require vcpkg toolchain
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    message(FATAL_ERROR "Run cmake with: cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()

# Include headers
include_directories(include)

# Collect sources
file(GLOB_RECURSE SOURCES
    src/*.cpp
)

# Locate vcpkg-installed imgui to get backend .cpp files
find_path(IMGUI_INCLUDE_DIRS "imgui.h")
set(IMGUI_BACKEND_DIR "${IMGUI_INCLUDE_DIRS}/backends")

list(APPEND SOURCES
    ${IMGUI_BACKEND_DIR}/imgui_impl_sdl.cpp
    ${IMGUI_BACKEND_DIR}/imgui_impl_opengl3.cpp
)

# Executable
add_executable(rk4_gui ${SOURCES})

# Dependencies
find_package(SDL2 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
find_package(Threads REQUIRED)

# Link
target_link_libraries(rk4_gui PRIVATE
    SDL2::SDL2
    SDL2::SDL2main
    imgui::imgui
    implot::implot
    Threads::Threads
)
