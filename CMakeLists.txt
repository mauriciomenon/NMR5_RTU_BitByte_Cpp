cmake_minimum_required(VERSION 3.21)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0" CACHE STRING "macOS deployment target used by CMake" FORCE)
endif()

# scripts/VERSION is the single source of truth for the version.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/scripts/VERSION" NMR5_VERSION)
string(STRIP "${NMR5_VERSION}" NMR5_VERSION)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/scripts/VERSION")

project(NMR5RTU VERSION ${NMR5_VERSION} LANGUAGES CXX)

# Names shared by the NMR5 RTU BitByte apps: the slug names every binary, package and product file; the display
# name is what the user reads. tests/check_version.cmake pins both.
set(NMR5_SLUG "nmr5-rtu-bitbyte-cpp")
set(NMR5_DISPLAY_NAME "NMR5 RTU BitByte (C++)")

include(GNUInstallDirs)
include(CTest)

# C++23 for std::expected (the Result of the Rust app's parsers and calculator).
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" NMR5_SYSTEM_PROCESSOR)
if(NMR5_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
    set(NMR5_DIST_ARCH "arm64")
elseif(NMR5_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$")
    set(NMR5_DIST_ARCH "amd64")
else()
    set(NMR5_DIST_ARCH "${NMR5_SYSTEM_PROCESSOR}")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
qt_standard_project_setup()

# Plain logic of the app (Qt Core only), tested module by module: the modules of the Rust lib.rs.
add_library(nmr5_core STATIC
    src/core/analog.cpp
    src/core/analog.h
    src/core/app.cpp
    src/core/app.h
    src/core/bitbyte.cpp
    src/core/bitbyte.h
    src/core/data.cpp
    src/core/data.h
    src/core/display.cpp
    src/core/display.h
    src/core/layout.cpp
    src/core/layout.h
    src/core/search.cpp
    src/core/search.h
    src/core/theme.cpp
    src/core/theme.h
)
target_include_directories(nmr5_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
# dlopen of the X11 libraries (src/core/display.cpp).
target_link_libraries(nmr5_core PUBLIC Qt6::Core ${CMAKE_DL_LIBS})
target_compile_definitions(nmr5_core PUBLIC NMR5_VERSION="${PROJECT_VERSION}")
# The tables (one CSV each, the only copy of the data) and the style sheet the themes fill, built into the exe.
qt_add_resources(nmr5_core core_files PREFIX "/" BASE resources FILES resources/style.qss)
qt_add_resources(nmr5_core data_files PREFIX "/"
    FILES data/rtu_rows.csv data/rtu_channel_rows.csv data/cable_rows.csv)

# "commit <hash> - <date>" of Sobre: the official build shortcuts export NMR5_BUILD_COMMIT (git rev-parse HEAD) and
# NMR5_BUILD_DATE (UTC, AAAA-MM-DD); any other build shows "dev".
set(NMR5_BUILD_COMMIT "$ENV{NMR5_BUILD_COMMIT}")
set(NMR5_BUILD_DATE "$ENV{NMR5_BUILD_DATE}")
if(NOT NMR5_BUILD_COMMIT MATCHES "^[0-9a-f]+$" OR NOT NMR5_BUILD_DATE MATCHES "^[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]$")
    set(NMR5_BUILD_COMMIT "")
    set(NMR5_BUILD_DATE "")
endif()
target_compile_definitions(nmr5_core PRIVATE
    NMR5_BUILD_COMMIT="${NMR5_BUILD_COMMIT}"
    NMR5_BUILD_DATE="${NMR5_BUILD_DATE}"
)

# The windows (Qt Widgets), a library so the smoke test drives the same code as the app.
add_library(nmr5_ui STATIC
    src/ui/app_icon.h
    src/ui/chart.cpp
    src/ui/chart.h
    src/ui/main_window.cpp
    src/ui/main_window.h
    src/ui/table.cpp
    src/ui/table.h
    src/ui/tabs.cpp
    src/ui/tabs.h
    src/ui/ui.cpp
    src/ui/ui.h
    src/ui/windows.cpp
    src/ui/windows.h
)
target_include_directories(nmr5_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/ui)
target_link_libraries(nmr5_ui PUBLIC nmr5_core Qt6::Widgets)
# Guia NMR5 (Ajuda > Guia NMR5): generated content shared by the five apps; copy it as is, never edit here. The @2x
# images are picked on HiDPI screens.
file(GLOB NMR5_GUIDE_IMAGES RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS guia/img/*.png)
qt_add_resources(nmr5_ui guide PREFIX "/" FILES guia/guia.html ${NMR5_GUIDE_IMAGES})
# Window icon: the PNG sizes of tools/sfx/nmr5_rtu.ico, as ":/icon/nmr5_<size>.png".
file(GLOB NMR5_ICON_FILES RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS tools/icon/*.png)
qt_add_resources(nmr5_ui app_icon PREFIX "/icon" BASE tools/icon FILES ${NMR5_ICON_FILES})

qt_add_executable(nmr5_rtu
    src/ui/main.cpp
)
target_link_libraries(nmr5_rtu PRIVATE nmr5_ui)

if(APPLE)
    set_property(TARGET nmr5_rtu PROPERTY MACOSX_DEPLOYMENT_TARGET "26.0")
endif()

# WIN32_EXECUTABLE: GUI subsystem on Windows, so no console window opens with the app.
set_target_properties(nmr5_rtu PROPERTIES OUTPUT_NAME "${NMR5_SLUG}" WIN32_EXECUTABLE TRUE)
if(WIN32)
    # Same icon resource as the single-file launcher: exe icon in Explorer, Start menu and Apps list.
    target_sources(nmr5_rtu PRIVATE tools/sfx/app.rc)
    # Version resource (Properties > Details); the single-file exe copies it from here.
    configure_file(tools/windows/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/nmr5_rtu_version.rc" @ONLY)
    target_sources(nmr5_rtu PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/nmr5_rtu_version.rc")
endif()

if(BUILD_TESTING)
    # Fails when README, the sources, CMake or docs disagree with scripts/VERSION.
    add_test(NAME nmr5_version_check
        COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DCONFIGURED=${PROJECT_VERSION}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_version.cmake")

    find_package(Qt6 REQUIRED COMPONENTS Test)
    # One QtTest executable per module of src/core, as the tests of each Rust module.
    foreach(module IN ITEMS analog app bitbyte data display layout search theme)
        add_executable(nmr5_${module}_tests tests/${module}_tests.cpp)
        target_link_libraries(nmr5_${module}_tests PRIVATE nmr5_core Qt6::Test)
        # External references read from the source tree (docs/banco_scada, the Web vectors).
        target_compile_definitions(nmr5_${module}_tests PRIVATE NMR5_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME nmr5_${module}_tests COMMAND nmr5_${module}_tests)
        if(WIN32)
            # Load the Qt DLLs we linked against, not whichever Qt is first on PATH.
            set_tests_properties(nmr5_${module}_tests PROPERTIES
                ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
        endif()
    endforeach()

    # The windows on the offscreen platform: menus, tabs, tables, converter, calculator, chart and dialogs.
    add_executable(nmr5_ui_smoke_tests tests/ui_smoke_tests.cpp)
    target_link_libraries(nmr5_ui_smoke_tests PRIVATE nmr5_ui Qt6::Test)
    add_test(NAME nmr5_ui_smoke_tests COMMAND nmr5_ui_smoke_tests)
    set_tests_properties(nmr5_ui_smoke_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    if(WIN32)
        set_property(TEST nmr5_ui_smoke_tests APPEND PROPERTY
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endif()

install(TARGETS nmr5_rtu
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(UNIX AND NOT APPLE)
    # Menu entry and icon of the .deb (also harmless inside the app folders).
    install(FILES tools/linux/${NMR5_SLUG}.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES tools/linux/${NMR5_SLUG}.png DESTINATION ${CMAKE_INSTALL_DATADIR}/pixmaps)
endif()

# GPL-2.0-or-later text in every product: app folder root (zip, single exe, installer); on Linux the package
# doc folder (the .deb, with a plain-text copyright file); scripts/bundle_debian.sh also puts it at the .run/zip root.
if(UNIX AND NOT APPLE)
    install(FILES LICENSE tools/linux/copyright DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/${NMR5_SLUG})
else()
    install(FILES LICENSE DESTINATION .)
endif()

set(CPACK_PACKAGE_NAME "${NMR5_SLUG}")
set(CPACK_PACKAGE_VENDOR "Mauricio Menon")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${NMR5_DISPLAY_NAME}: BITBYTE/PNTNO conversion, analog calculator and RTU/cable tables of the NMR5 SCADA")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
# Products come only from the build shortcuts (build, tests, then packages); the .deb is made there with
# cpack -G DEB. The built-in "package" target writes into the build tree, never into dist/.
set(CPACK_GENERATOR "TGZ;ZIP")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Mauricio Menon <54405514+mauriciomenon@users.noreply.github.com>")
# "nmr5-rtu" is the package name used up to 0.2.5: apt removes it when this one is installed.
set(CPACK_DEBIAN_PACKAGE_CONFLICTS "nmr5-rtu")
set(CPACK_DEBIAN_PACKAGE_REPLACES "nmr5-rtu")
set(CPACK_DEBIAN_PACKAGE_PROVIDES "nmr5-rtu")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
# Qt Widgets only: dpkg-shlibdeps finds every library the app links.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME "${NMR5_SLUG}-${PROJECT_VERSION}-debian-${NMR5_DIST_ARCH}.deb")

include(CPack)
