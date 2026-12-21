cmake_minimum_required(VERSION 3.15)
project(evo-vision-sim VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# для релизной сборки 
set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
set(CMAKE_INSTALL_RPATH "$ORIGIN/lib")
set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
# ~для релизной сборки


find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

if(NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/assets")
    file(CREATE_LINK 
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" 
        "${CMAKE_CURRENT_BINARY_DIR}/assets" 
        SYMBOLIC)
endif()

add_executable(evo-vision-sim 
    main.cpp

    simulation/types/point.cpp
    simulation/types/color.cpp
    simulation/types/colorset.cpp

    simulation/genome/genome.cpp
    simulation/creature/creature.cpp
    simulation/world/world.cpp

    graphics/render.cpp
    simulation/simulator.cpp
    terminal/terminal.cpp
)

target_link_libraries(evo-vision-sim PRIVATE SFML::Graphics SFML::Window SFML::System)

target_include_directories(evo-vision-sim PRIVATE ${CMAKE_SOURCE_DIR})
