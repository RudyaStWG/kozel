cmake_minimum_required(VERSION 3.10)
project(MyCardGame)

set(SFML_DIR "Z:/SFML-2.5.1-windows-vc15-64-bit/SFML-2.5.1/lib/cmake/SFML")


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)


set(SOURCES
    src/main.cpp
    src/Game.cpp
    src/Card.cpp
    src/Deck.cpp
    src/Player.cpp
    src/HvalenkaSystem.cpp
    src/Renderer.cpp
)


add_executable(MyCardGame ${SOURCES})


target_link_libraries(MyCardGame PRIVATE 
    sfml-graphics 
    sfml-window 
    sfml-system
)


target_include_directories(MyCardGame PRIVATE 
    ${SFML_INCLUDE_DIR}
    ${CMAKE_SOURCE_DIR}/src
)


target_link_directories(MyCardGame PRIVATE ${SFML_LIBRARY_DIR})

add_custom_command(TARGET MyCardGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/assets
    ${CMAKE_BINARY_DIR}/assets
    COMMENT "Copying assets..."
)