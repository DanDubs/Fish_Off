cmake_minimum_required(VERSION 3.11)
project(setup)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#### Setup Directories ####
# Main output directory
SET(OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/")
# Output the finished program (and DLLs) into build/bin
SET(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIRECTORY})

#### Add External Dependencies ####
set(SFML_BUILD_AUDIO   OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
add_subdirectory("lib/SFML")
set(SFML_INCS "lib/SFML/include")
link_directories("${CMAKE_BINARY_DIR}/lib/SFML/lib")

#### Fishing Game ####
add_executable(Fish_Off
    main.cpp
    Game.cpp
    Pond.cpp
    Rod.cpp
    Rival.cpp
    Screens.cpp
    Shop.cpp)
target_include_directories(Fish_Off PRIVATE ${SFML_INCS} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Fish_Off sfml-graphics)