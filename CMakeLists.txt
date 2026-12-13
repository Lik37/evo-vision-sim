cmake_minimum_required(VERSION 3.15)
project(evo-vision-sim VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

if(NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/assets")
    file(CREATE_LINK 
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" 
        "${CMAKE_CURRENT_BINARY_DIR}/assets" 
        SYMBOLIC)
endif()

add_executable(evo-vision-sim 
    main.cpp
    
    logic/types/point.cpp
    logic/types/color.cpp
    logic/types/colorset.cpp

    logic/genome/genome.cpp
    logic/creature/creature.cpp
    logic/world/world.cpp
)

target_link_libraries(evo-vision-sim PRIVATE SFML::Graphics SFML::Window SFML::System)
