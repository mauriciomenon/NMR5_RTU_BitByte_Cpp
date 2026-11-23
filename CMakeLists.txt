cmake_minimum_required(VERSION 3.21)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0" CACHE STRING "macOS deployment target used by CMake" FORCE)
endif()

# scripts/VERSION is the single source of truth for the version.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/scripts/VERSION" NMR5_VERSION)
string(STRIP "${NMR5_VERSION}" NMR5_VERSION)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/scripts/VERSION")

project(NMR5RTU VERSION ${NMR5_VERSION} LANGUAGES CXX)

# Names shared by the three NMR5 RTU apps (Java, Python, C++): the slug names every binary, package and
# product file; the display name is what the user reads. tests/check_version.cmake pins both.
set(NMR5_SLUG "nmr5-rtu-bitbyte-cpp")
set(NMR5_DISPLAY_NAME "NMR5 RTU BitByte (C++)")
set(NMR5_REPO_URL "https://github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp")
set(NMR5_GITLAB_URL "https://gitlab.com/mauricio.menon/nmr5_rtu_bitbyte_cpp")

include(GNUInstallDirs)
include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" NMR5_SYSTEM_PROCESSOR)
if(NMR5_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
    set(NMR5_DIST_ARCH "arm64")
elseif(NMR5_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$")
    set(NMR5_DIST_ARCH "amd64")
else()
    set(NMR5_DIST_ARCH "${NMR5_SYSTEM_PROCESSOR}")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)

if(Qt6_VERSION VERSION_GREATER_EQUAL "6.8.0")
    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)
endif()

qt_standard_project_setup()

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

add_library(nmr5_calculators STATIC
    src/AnalogCalculator.cpp
    src/AnalogCalculator.h
    src/InputText.h
    src/PointCalculator.cpp
    src/PointCalculator.h
)

target_include_directories(nmr5_calculators
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(nmr5_calculators
    PUBLIC
        Qt6::Core
)

add_library(nmr5_backend STATIC
    src/AppBackend.cpp
    src/AppBackend.h
    src/DisplayMode.cpp
    src/DisplayMode.h
)

target_link_libraries(nmr5_backend
    PUBLIC
        nmr5_calculators
        Qt6::Core
        # dlopen of the X11 libraries (src/DisplayMode.cpp).
        ${CMAKE_DL_LIBS}
)

qt_add_executable(nmr5_rtu
    src/AppIcon.h
    src/main.cpp
    src/TableData.cpp
    src/TableData.h
    src/TableProvider.cpp
    src/TableProvider.h
)

qt_add_resources(nmr5_rtu table_data
    PREFIX "/"
    FILES
        data/rtu_rows.csv
        data/cable_rows.csv
        data/rtu_channel_rows.csv
)

# Guia NMR5 (Ajuda > Guia NMR5): generated content shared by the five apps; copy it as is, never edit here.
# The @2x images are picked on HiDPI screens.
file(GLOB NMR5_GUIDE_IMAGES RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS guia/img/*.png)
set(NMR5_GUIDE_FILES guia/guia.html ${NMR5_GUIDE_IMAGES})
qt_add_resources(nmr5_rtu guide PREFIX "/" FILES ${NMR5_GUIDE_FILES})

# Window icon (src/AppIcon.h): the PNG sizes of tools/sfx/nmr5_rtu.ico, as ":/icon/nmr5_<size>.png".
file(GLOB NMR5_ICON_FILES RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS tools/icon/*.png)
qt_add_resources(nmr5_rtu app_icon PREFIX "/icon" BASE tools/icon FILES ${NMR5_ICON_FILES})

qt_add_qml_module(nmr5_rtu
    URI NMR5
    VERSION 1.0
    QML_FILES
        qml/CalcField.qml
        qml/CopyMenu.qml
        qml/DataPanel.qml
        qml/FieldLabel.qml
        qml/Main.qml
        qml/ResultRow.qml
        qml/ResultValue.qml
        qml/ScaleChart.qml
        qml/SectionBox.qml
        qml/Theme.qml
)

target_link_libraries(nmr5_rtu
    PRIVATE
        nmr5_backend
        nmr5_calculators
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)

if(APPLE)
    set_property(TARGET nmr5_rtu PROPERTY MACOSX_DEPLOYMENT_TARGET "26.0")
endif()

# WIN32_EXECUTABLE: GUI subsystem on Windows, so no console window opens with the app.
set_target_properties(nmr5_rtu PROPERTIES OUTPUT_NAME "${NMR5_SLUG}" WIN32_EXECUTABLE TRUE)
# Build number and date of the Sobre dialog: the official build shortcuts export NMR5_BUILD_NUMBER
# (git rev-list --count HEAD) and NMR5_BUILD_DATE (UTC, AAAA-MM-DD); any other build shows "build dev".
set(NMR5_BUILD_NUMBER "$ENV{NMR5_BUILD_NUMBER}")
set(NMR5_BUILD_DATE "$ENV{NMR5_BUILD_DATE}")
if(NOT NMR5_BUILD_NUMBER MATCHES "^[0-9]+$" OR NOT NMR5_BUILD_DATE MATCHES "^[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]$")
    set(NMR5_BUILD_NUMBER "")
    set(NMR5_BUILD_DATE "")
endif()
target_compile_definitions(nmr5_rtu PRIVATE
    NMR5_BUILD_NUMBER="${NMR5_BUILD_NUMBER}"
    NMR5_BUILD_DATE="${NMR5_BUILD_DATE}"
    NMR5_VERSION="${PROJECT_VERSION}"
    NMR5_SLUG="${NMR5_SLUG}"
    NMR5_DISPLAY_NAME="${NMR5_DISPLAY_NAME}"
    NMR5_REPO_URL="${NMR5_REPO_URL}"
    NMR5_GITLAB_URL="${NMR5_GITLAB_URL}"
)
if(WIN32)
    # Same icon resource as the single-file launcher: exe icon in Explorer, Start menu and Apps list.
    target_sources(nmr5_rtu PRIVATE tools/sfx/app.rc)
    # Version resource (Properties > Details); the single-file exe copies it from here.
    configure_file(tools/windows/version.rc.in "${CMAKE_CURRENT_BINARY_DIR}/nmr5_rtu_version.rc" @ONLY)
    target_sources(nmr5_rtu PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/nmr5_rtu_version.rc")
endif()

if(BUILD_TESTING)
    # Fails when README, main.cpp, CMake or docs disagree with scripts/VERSION.
    add_test(NAME nmr5_version_check
        COMMAND ${CMAKE_COMMAND} "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}" "-DCONFIGURED=${PROJECT_VERSION}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_version.cmake")

    find_package(Qt6 REQUIRED COMPONENTS Test)

    add_executable(nmr5_calculator_tests
        src/TableData.cpp
        src/TableData.h
        src/TableProvider.cpp
        src/TableProvider.h
        tests/calculator_tests.cpp
    )

    target_link_libraries(nmr5_calculator_tests
        PRIVATE
            nmr5_backend
            nmr5_calculators
            Qt6::Gui
            Qt6::Test
    )

    # compiledTablesMatchCsv reads data/*.csv from the source tree.
    target_compile_definitions(nmr5_calculator_tests PRIVATE NMR5_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

    add_test(NAME nmr5_calculator_tests COMMAND nmr5_calculator_tests)

    # Main window on a small screen (qml/Main.qml on the offscreen platform).
    add_executable(nmr5_window_tests
        src/TableData.cpp
        src/TableData.h
        src/TableProvider.cpp
        src/TableProvider.h
        tests/window_tests.cpp
    )
    target_link_libraries(nmr5_window_tests
        PRIVATE
            nmr5_backend
            Qt6::Gui
            Qt6::Qml
            Qt6::Quick
            Qt6::QuickControls2
            Qt6::Test
    )
    qt_add_resources(nmr5_window_tests guide PREFIX "/" FILES ${NMR5_GUIDE_FILES})
    qt_add_resources(nmr5_window_tests app_icon PREFIX "/icon" BASE tools/icon FILES ${NMR5_ICON_FILES})
    # The test builds its own NMR5 module folder from qml/*.qml.
    target_compile_definitions(nmr5_window_tests PRIVATE NMR5_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME nmr5_window_tests COMMAND nmr5_window_tests)

    if(WIN32)
        # Load the Qt DLLs we linked against, not whichever Qt is first on PATH.
        set_tests_properties(nmr5_calculator_tests nmr5_window_tests PROPERTIES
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

# The data folder keeps its old name: a user may have CSV overrides there (src/TableProvider.cpp).
install(DIRECTORY data/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/nmr5-rtu/data
    FILES_MATCHING PATTERN "*.csv"
)

set(CPACK_PACKAGE_NAME "${NMR5_SLUG}")
set(CPACK_PACKAGE_VENDOR "Mauricio Menon")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${NMR5_DISPLAY_NAME}: BITBYT/PNTNO conversion, analog calculator and RTU/cable tables of the NMR5 SCADA")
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
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME "${NMR5_SLUG}-${PROJECT_VERSION}-debian-${NMR5_DIST_ARCH}.deb")
# QML modules are loaded at runtime, so dpkg-shlibdeps cannot see them.
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtqml-workerscript, qml6-module-qtquick-window")

include(CPack)
