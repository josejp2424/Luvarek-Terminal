cmake_minimum_required(VERSION 3.18)
project(LuvarekTerminal VERSION 1.0.5 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)
include(GNUInstallDirs)
find_package(Qt6 6.6 REQUIRED COMPONENTS Widgets)
option(LUVAREK_USE_SYSTEM_QTERMWIDGET "Link an externally installed compatible QTermWidget instead of bundled engine" OFF)
if(LUVAREK_USE_SYSTEM_QTERMWIDGET)
    message(FATAL_ERROR "Luvarek Terminal requires its bundled engine for complete unlimited history support. Use any compatible Qt6 SDK with the bundled engine.")
else()
    include(cmake/BundledQTermWidget.cmake)
endif()
add_executable(luvarek-terminal
    src/main.cpp src/mainwindow.cpp src/preferences.cpp src/settings.cpp src/i18n.cpp src/welcome.cpp src/sessiontheme.cpp
    assets/resources.qrc ${QTW_QRC})
target_compile_definitions(luvarek-terminal PRIVATE LUVAREK_VERSION="${PROJECT_VERSION}")
target_compile_options(luvarek-terminal PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra>)
target_link_libraries(luvarek-terminal PRIVATE Qt6::Widgets ${LUVAREK_ENGINE_TARGET})
install(TARGETS luvarek-terminal RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/org.essora.LuvarekTerminal.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(DIRECTORY assets/icons/hicolor DESTINATION ${CMAKE_INSTALL_DATADIR}/icons)
install(FILES LICENSE README.md CHANGELOG.md TESTING.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/luvarek-terminal)
install(DIRECTORY licenses/ DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/luvarek-terminal/licenses)
install(FILES translations/README.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/luvarek-terminal/translations)
install(FILES third_party/qtermwidget/LICENSE third_party/qtermwidget/LICENSE.LGPL2+
    third_party/qtermwidget/LICENSE.BSD-3-clause third_party/qtermwidget/AUTHORS
    third_party/QTERMWIDGET-NOTICE.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/luvarek-terminal/third-party/qtermwidget)
