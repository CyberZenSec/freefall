cmake_minimum_required(VERSION 3.21)
project(freefall-omarchy LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 DBus Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB freefall-omarchy_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM freefall-omarchy_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(freefall-omarchy_core STATIC ${freefall-omarchy_sources})
target_include_directories(freefall-omarchy_core PUBLIC src)
target_link_libraries(freefall-omarchy_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus)
target_compile_options(freefall-omarchy_core PUBLIC -Wall -Wextra)

add_executable(freefall-omarchy src/main.cpp src/resources.qrc)
target_link_libraries(freefall-omarchy PRIVATE freefall-omarchy_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(freefall-omarchy_tests tests/freefall-omarchy_tests.cpp src/resources.qrc)
target_link_libraries(freefall-omarchy_tests PRIVATE freefall-omarchy_core Qt6::Test)
add_test(NAME freefall-omarchy_tests COMMAND freefall-omarchy_tests)
set_tests_properties(freefall-omarchy_tests PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)

# `cmake --install build --prefix ~/.local` puts the app in the launcher
# before it is packaged; a package installs the same files under /usr.
include(GNUInstallDirs)
install(TARGETS freefall-omarchy RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES share/freefall-omarchy.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES share/freefall-omarchy.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/freefall-omarchy)

# Stage Freefall's dependency-free grammar, shared unchanged with the server.
set(preview_dir "${CMAKE_CURRENT_BINARY_DIR}/lib/freefall-omarchy")
foreach(module __init__ instant platforms draw open_links commands act/__init__ act/keys)
  configure_file("../../src/freefall/${module}.py" "${preview_dir}/freefall/${module}.py" COPYONLY)
endforeach()
configure_file(preview.py "${preview_dir}/preview.py" COPYONLY)
configure_file(voice.py "${preview_dir}/voice.py" COPYONLY)
install(DIRECTORY "${preview_dir}" DESTINATION lib)
install(FILES ../../LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/freefall-omarchy RENAME LICENSE.upstream)
