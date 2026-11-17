# Fails when any place disagrees with scripts/VERSION, the single source of truth, or with the app names.
# Usage: cmake -DROOT=<repo root> [-DCONFIGURED=<PROJECT_VERSION>] -P tests/check_version.cmake

file(READ "${ROOT}/scripts/VERSION" version)
string(STRIP "${version}" version)
set(errors "")

if(NOT version MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    string(APPEND errors "scripts/VERSION is not X.Y.Z: '${version}'\n")
endif()

if(DEFINED CONFIGURED AND NOT CONFIGURED STREQUAL version)
    string(APPEND errors "build tree was configured for ${CONFIGURED}; re-run cmake\n")
endif()

file(READ "${ROOT}/CMakeLists.txt" cmakelists)
if(cmakelists MATCHES "project\\([A-Za-z0-9_]+ +VERSION +[0-9]")
    string(APPEND errors "CMakeLists.txt hard-codes the project version\n")
endif()

file(READ "${ROOT}/src/main.cpp" main_cpp)
if(NOT main_cpp MATCHES "setApplicationVersion\\(QStringLiteral\\(NMR5_VERSION\\)\\)")
    string(APPEND errors "src/main.cpp must set the version from NMR5_VERSION\n")
endif()

file(READ "${ROOT}/README.md" readme)
string(FIND "${readme}" "Versao atual: `${version}`" readme_pos)
if(readme_pos EQUAL -1)
    string(APPEND errors "README.md lacks the line: Versao atual: `${version}`\n")
endif()

# Product file names quoted in docs must carry the current version.
foreach(doc README.md VALIDATION_MATRIX.md runtimes/README.md tools/sfx/README.md)
    file(READ "${ROOT}/${doc}" text)
    string(REGEX MATCHALL "nmr5-rtu-bitbyte-cpp-[0-9]+\\.[0-9]+\\.[0-9]+" names "${text}")
    foreach(name IN LISTS names)
        string(REGEX REPLACE "^nmr5-rtu-bitbyte-cpp-" "" found "${name}")
        if(NOT found STREQUAL version)
            string(APPEND errors "${doc} mentions ${name}, expected version ${version}\n")
        endif()
    endforeach()
endforeach()

string(FIND "${readme}" "| Versao do app | ${version} |" readme_pos)
if(readme_pos EQUAL -1)
    string(APPEND errors "README.md table lacks the row: | Versao do app | ${version} |\n")
endif()

# Names: slug "nmr5-rtu-bitbyte-cpp" and display name "NMR5 RTU BitByte (C++)" are written out in the
# files below (CMake cannot feed them all). Each "file|text" must be found, so a rename cannot stop
# half way. The Qt organization/application names and the data folder must NOT change: they locate
# the user's settings and CSV overrides.
set(name_checks
    "CMakeLists.txt|set(NMR5_SLUG \"nmr5-rtu-bitbyte-cpp\")"
    "CMakeLists.txt|set(NMR5_DISPLAY_NAME \"NMR5 RTU BitByte (C++)\")"
    "CMakeLists.txt|OUTPUT_NAME \"\${NMR5_SLUG}\""
    "CMakeLists.txt|set(CPACK_PACKAGE_NAME \"\${NMR5_SLUG}\")"
    "CMakeLists.txt|set(CPACK_DEBIAN_PACKAGE_REPLACES \"nmr5-rtu\")"
    "src/main.cpp|setApplicationDisplayName(QStringLiteral(\"NMR5 RTU BitByte \" NMR5_VERSION \" - C++\"))"
    "src/main.cpp|setOrganizationName(QStringLiteral(\"NMR5\"))"
    "src/main.cpp|setApplicationName(QStringLiteral(\"NMR5 RTU\"))"
    "src/TableProvider.cpp|../share/nmr5-rtu/data/"
    "qml/Main.qml|title: Qt.application.displayName"
    "tools/installer/nmr5_rtu.nsi|!define APP_NAME \"NMR5 RTU BitByte (C++)\""
    "tools/installer/nmr5_rtu.nsi|!define APP_SLUG \"nmr5-rtu-bitbyte-cpp\""
    "tools/installer/nmr5_rtu.nsi|\\NMR5RTU\""
    "tools/linux/nmr5-rtu-bitbyte-cpp.desktop|Name=NMR5 RTU BitByte (C++)"
    "tools/linux/nmr5-rtu-bitbyte-cpp.desktop|Exec=nmr5-rtu-bitbyte-cpp"
    "scripts/package_w11.ps1|\$BaseName = \"nmr5-rtu-bitbyte-cpp-\$Version-w11-\$Arch\""
    "scripts/package_w11.ps1|-CacheId \"nmr5-rtu-bitbyte-cpp-\$Version\""
    "scripts/package_w11.ps1|-ExeRel \"bin\\nmr5-rtu-bitbyte-cpp.exe\""
    "scripts/build_debian.sh|base_name=\"nmr5-rtu-bitbyte-cpp-\$version-debian-\$arch\""
    "scripts/build_debian.sh|make_run.sh\" \"nmr5-rtu-bitbyte-cpp-\$version\""
    "scripts/package_macos.sh|app_name=\"NMR5 RTU BitByte (C++)\""
    "README.md|# NMR5 RTU BitByte (C++)"
    "README.md|github.com/mauriciomenon/NMR5_RTU_BitByte_Cpp"
)
foreach(check IN LISTS name_checks)
    string(FIND "${check}" "|" bar)
    string(SUBSTRING "${check}" 0 ${bar} check_file)
    math(EXPR after "${bar} + 1")
    string(SUBSTRING "${check}" ${after} -1 needle)
    file(READ "${ROOT}/${check_file}" text)
    string(FIND "${text}" "${needle}" needle_pos)
    if(needle_pos EQUAL -1)
        string(APPEND errors "${check_file} lacks: ${needle}\n")
    endif()
endforeach()

# tools/versions.env is the single place for tool versions: the README table must show each pinned
# value in a row that names its key, and the CI files must use the pinned container image.
file(STRINGS "${ROOT}/tools/versions.env" manifest REGEX "^[A-Z0-9_]+_(VERSION|MAJOR|MIN|IMAGE)=")
file(STRINGS "${ROOT}/README.md" readme_lines REGEX "^\\|")
foreach(entry IN LISTS manifest)
    string(REGEX MATCH "^([A-Z0-9_]+)=\"?([^\"]*)\"?$" matched "${entry}")
    set(key "${CMAKE_MATCH_1}")
    set(value "${CMAKE_MATCH_2}")
    set(found FALSE)
    foreach(line IN LISTS readme_lines)
        string(FIND "${line}" "`${key}`" key_pos)
        string(FIND "${line}" "${value}" value_pos)
        if(NOT key_pos EQUAL -1 AND NOT value_pos EQUAL -1)
            set(found TRUE)
        endif()
    endforeach()
    if(NOT found)
        string(APPEND errors "README.md needs a table row with `${key}` and ${value} (tools/versions.env)\n")
    endif()
    set(ci_files "")
    if(key STREQUAL "CI_CONTAINER_IMAGE")
        set(ci_files .github/workflows/ci.yml .gitlab-ci.yml)
    elseif(key STREQUAL "CI_RUNNER_IMAGE")
        set(ci_files .github/workflows/ci.yml)
    endif()
    foreach(ci_file IN LISTS ci_files)
        file(READ "${ROOT}/${ci_file}" ci_text)
        string(FIND "${ci_text}" "${value}" ci_pos)
        if(ci_pos EQUAL -1)
            string(APPEND errors "${ci_file} does not use ${key}=${value}\n")
        endif()
    endforeach()
endforeach()
if(NOT manifest)
    string(APPEND errors "tools/versions.env lists no pinned versions\n")
endif()

if(errors)
    message(FATAL_ERROR "Version check failed:\n${errors}")
endif()
message(STATUS "Version ${version} is consistent")
