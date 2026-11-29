cmake_minimum_required(VERSION 3.22)

project(textclock-ng
    VERSION 0.1.0
    DESCRIPTION "A small window that shows the time as text"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build the unit tests" ON)

# Optional platform integrations: AUTO (use if found), ON (required), OFF.
set(TEXTCLOCK_X11 AUTO CACHE STRING
    "X11 window hints (skip taskbar, dock type) via libxcb: AUTO, ON or OFF")
set_property(CACHE TEXTCLOCK_X11 PROPERTY STRINGS AUTO ON OFF)
set(TEXTCLOCK_LAYER_SHELL AUTO CACHE STRING
    "Wayland positioning and stacking via layer-shell-qt: AUTO, ON or OFF")
set_property(CACHE TEXTCLOCK_LAYER_SHELL PROPERTY STRINGS AUTO ON OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.5)

# Resolves an AUTO/ON/OFF feature option. Sets <result_var> to TRUE if the
# feature should be built; fails the configure step if it was required (ON)
# but <found> is false.
function(textclock_resolve_feature option found reason result_var)
    if(${option} STREQUAL "AUTO")
        if(found)
            message(STATUS "${option}: enabled")
        else()
            message(STATUS "${option}: disabled (${reason})")
        endif()
        set(${result_var} ${found} PARENT_SCOPE)
    elseif(${option})
        if(NOT found)
            message(FATAL_ERROR "${option}=ON but ${reason}")
        endif()
        message(STATUS "${option}: enabled")
        set(${result_var} TRUE PARENT_SCOPE)
    else()
        message(STATUS "${option}: disabled (by option)")
        set(${result_var} FALSE PARENT_SCOPE)
    endif()
endfunction()

# X11: needs libxcb and a Qt built with the xcb platform plugin.
set(textclock_x11_found FALSE)
set(textclock_x11_reason "")
if(NOT TEXTCLOCK_X11 STREQUAL "AUTO" AND NOT TEXTCLOCK_X11)
    # Explicitly disabled; don't look.
else()
    get_target_property(textclock_qt_gui_features Qt6::Gui QT_ENABLED_PUBLIC_FEATURES)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(XCB QUIET IMPORTED_TARGET xcb)
    endif()
    if(NOT "xcb" IN_LIST textclock_qt_gui_features)
        set(textclock_x11_reason "Qt was built without xcb support")
    elseif(NOT XCB_FOUND)
        set(textclock_x11_reason "libxcb was not found via pkg-config")
    else()
        set(textclock_x11_found TRUE)
    endif()
endif()
textclock_resolve_feature(TEXTCLOCK_X11 "${textclock_x11_found}"
    "${textclock_x11_reason}" TEXTCLOCK_HAVE_XCB)

# Wayland layer-shell: needs layer-shell-qt (Qt6 / Plasma 6 era).
set(textclock_ls_found FALSE)
if(NOT TEXTCLOCK_LAYER_SHELL STREQUAL "AUTO" AND NOT TEXTCLOCK_LAYER_SHELL)
    # Explicitly disabled; don't look.
else()
    find_package(LayerShellQt 6.0 QUIET)
    set(textclock_ls_found ${LayerShellQt_FOUND})
endif()
textclock_resolve_feature(TEXTCLOCK_LAYER_SHELL "${textclock_ls_found}"
    "layer-shell-qt was not found" TEXTCLOCK_HAVE_LAYER_SHELL)

function(textclock_set_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# Platform-independent logic, shared by the app and the tests.
add_library(textclock-core STATIC
    src/options.cpp
    src/options.h
    src/placement.cpp
    src/placement.h
    src/singleinstance.cpp
    src/singleinstance.h
    src/timezones.cpp
    src/timezones.h
    src/timeformatter.cpp
    src/timeformatter.h)
target_include_directories(textclock-core PUBLIC src)
target_link_libraries(textclock-core PUBLIC Qt6::Gui)
target_compile_definitions(textclock-core PUBLIC
    QT_NO_CAST_FROM_ASCII
    QT_NO_CAST_TO_ASCII
    QT_DISABLE_DEPRECATED_UP_TO=0x060500
    $<$<BOOL:${TEXTCLOCK_HAVE_XCB}>:TEXTCLOCK_HAVE_XCB>
    $<$<BOOL:${TEXTCLOCK_HAVE_LAYER_SHELL}>:TEXTCLOCK_HAVE_LAYER_SHELL>)
textclock_set_warnings(textclock-core)

qt_add_executable(textclock-ng
    src/main.cpp
    src/clockwidget.cpp
    src/clockwidget.h
    src/platform.cpp
    src/platform.h)
target_compile_definitions(textclock-ng PRIVATE
    TEXTCLOCK_VERSION="${PROJECT_VERSION}")
target_link_libraries(textclock-ng PRIVATE textclock-core Qt6::Widgets)
if(TEXTCLOCK_HAVE_XCB)
    target_link_libraries(textclock-ng PRIVATE PkgConfig::XCB)
endif()
if(TEXTCLOCK_HAVE_LAYER_SHELL)
    target_link_libraries(textclock-ng PRIVATE LayerShellQt::Interface)
endif()
textclock_set_warnings(textclock-ng)

install(TARGETS textclock-ng RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/textclock-ng.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
