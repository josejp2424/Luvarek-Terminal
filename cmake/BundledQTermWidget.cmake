# A private static build of QTermWidget 2.1.0 using the Qt6 already selected by
# the parent project. No LXQt build tools, plugin installation or second Qt SDK.
include(GenerateExportHeader)
include(CheckCXXSymbolExists)
set(QTW_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qtermwidget/lib")
set(QTW_GENERATED "${CMAKE_CURRENT_BINARY_DIR}/qtermwidget-generated")
file(MAKE_DIRECTORY "${QTW_GENERATED}")
set(QTERMWIDGET_VERSION_MAJOR 2)
set(QTERMWIDGET_VERSION_MINOR 1)
set(QTERMWIDGET_VERSION_PATCH 0)
configure_file("${QTW_SOURCE}/qtermwidget_version.h.in"
               "${QTW_GENERATED}/qtermwidget_version.h" @ONLY)
set(QTW_SRCS BlockArray ColorScheme Emulation Filter History HistorySearch
    KeyboardTranslator konsole_wcwidth kprocess kpty kptydevice kptyprocess
    Pty qtermwidget Screen ScreenWindow SearchBar Session ShellCommand
    TerminalCharacterDecoder TerminalDisplay tools Vt102Emulation InlineGraphics)
list(TRANSFORM QTW_SRCS PREPEND "${QTW_SOURCE}/")
list(TRANSFORM QTW_SRCS APPEND ".cpp")
file(GLOB QTW_HEADERS CONFIGURE_DEPENDS "${QTW_SOURCE}/*.h")
add_library(luvarek-qtermwidget STATIC ${QTW_SRCS} ${QTW_HEADERS} "${QTW_SOURCE}/SearchBar.ui")
set_target_properties(luvarek-qtermwidget PROPERTIES
    AUTOMOC ON AUTOUIC ON POSITION_INDEPENDENT_CODE ON)
find_package(ZLIB REQUIRED)
target_link_libraries(luvarek-qtermwidget PUBLIC Qt6::Widgets PRIVATE ZLIB::ZLIB)
target_compile_definitions(luvarek-qtermwidget PRIVATE
    HAVE_POSIX_OPENPT HAVE_SYS_TIME_H _FILE_OFFSET_BITS=64
    KB_LAYOUT_DIR=":/luvarek-engine/kb-layouts"
    COLORSCHEMES_DIR=":/luvarek-engine/color-schemes"
    TRANSLATIONS_DIR=":/luvarek-engine/translations")
check_cxx_symbol_exists(updwtmpx "utmpx.h" LUVAREK_HAVE_UPDWTMPX)
if(LUVAREK_HAVE_UPDWTMPX)
    target_compile_definitions(luvarek-qtermwidget PRIVATE HAVE_UPDWTMPX)
endif()
generate_export_header(luvarek-qtermwidget
    BASE_NAME QTERMWIDGET
    EXPORT_FILE_NAME "${QTW_GENERATED}/qtermwidget_export.h")
target_include_directories(luvarek-qtermwidget PUBLIC "${QTW_SOURCE}" "${QTW_GENERATED}")
# Optional external Unicode-width support; glibc wcwidth is the upstream
# fallback, so libutf8proc headers are not required to compile.
option(LUVAREK_USE_UTF8PROC "Use system libutf8proc when available" ON)
if(LUVAREK_USE_UTF8PROC)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(UTF8PROC QUIET IMPORTED_TARGET libutf8proc)
    endif()
    if(TARGET PkgConfig::UTF8PROC)
        target_compile_definitions(luvarek-qtermwidget PRIVATE HAVE_UTF8PROC)
        target_link_libraries(luvarek-qtermwidget PRIVATE PkgConfig::UTF8PROC)
    endif()
endif()
# Embed keyboard layouts, color schemes and translations directly in the app.
# Files in this QRC are data; no global /usr/share/qtermwidget6 needed.
set(QTW_QRC "${CMAKE_CURRENT_BINARY_DIR}/luvarek-engine.qrc")
file(WRITE "${QTW_QRC}" "<RCC><qresource prefix=\"/luvarek-engine\">\n")
foreach(kind kb-layouts color-schemes)
    file(GLOB_RECURSE data_files CONFIGURE_DEPENDS RELATIVE "${QTW_SOURCE}" "${QTW_SOURCE}/${kind}/*")
    foreach(rel IN LISTS data_files)
        if(rel MATCHES "\\.(keytab|colorscheme|schema)$")
            file(APPEND "${QTW_QRC}" "<file alias=\"${rel}\">${QTW_SOURCE}/${rel}</file>\n")
        endif()
    endforeach()
endforeach()
set(QTW_QM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qtermwidget-qm")
file(GLOB qms CONFIGURE_DEPENDS "${QTW_QM_DIR}/*.qm")
foreach(qm IN LISTS qms)
    get_filename_component(name "${qm}" NAME)
    file(APPEND "${QTW_QRC}" "<file alias=\"translations/${name}\">${qm}</file>\n")
endforeach()
file(APPEND "${QTW_QRC}" "</qresource></RCC>\n")
set(LUVAREK_ENGINE_TARGET luvarek-qtermwidget)
