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

# The app window (Qt Widgets).
qt_add_executable(nmr5_rtu
    src/ui/main.cpp
)

# Window icon: the PNG sizes of tools/sfx/nmr5_rtu.ico, as ":/icon/nmr5_<size>.png".
file(GLOB NMR5_ICON_FILES RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS tools/icon/*.png)
qt_add_resources(nmr5_rtu app_icon PREFIX "/icon" BASE tools/icon FILES ${NMR5_ICON_FILES})

target_link_libraries(nmr5_rtu PRIVATE Qt6::Widgets)
target_compile_definitions(nmr5_rtu PRIVATE NMR5_VERSION="${PROJECT_VERSION}")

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
