# Fails when any place disagrees with scripts/VERSION, the single source of truth.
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
    string(REGEX MATCHALL "nmr5-rtu-(cpp-)?[0-9]+\\.[0-9]+\\.[0-9]+" names "${text}")
    foreach(name IN LISTS names)
        string(REGEX REPLACE "^nmr5-rtu-(cpp-)?" "" found "${name}")
        if(NOT found STREQUAL version)
            string(APPEND errors "${doc} mentions ${name}, expected version ${version}\n")
        endif()
    endforeach()
endforeach()

if(errors)
    message(FATAL_ERROR "Version check failed:\n${errors}")
endif()
message(STATUS "Version ${version} is consistent")
