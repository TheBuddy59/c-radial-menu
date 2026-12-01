cmake_minimum_required(VERSION 3.16)
project(crmenu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui GuiPrivate Widgets WaylandClient Network)
find_package(LayerShellQt REQUIRED)

add_executable(crmenu main.cpp config.cpp radialwindow.cpp radialCard.cpp)
add_library(crmenu_headers INTERFACE)

target_include_directories(crmenu_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(crmenu PRIVATE crmenu_headers 
    Qt6::Core 
    Qt6::Gui 
    Qt6::Widgets 
    Qt6::WaylandClient
    Qt6::GuiPrivate
    Qt6::Network
    LayerShellQt::Interface
)

target_compile_options(crmenu PRIVATE -Wall -Wextra)

