# Usage: cmake -DFILE=<elf binary> -P remove_rpath.cmake
if(NOT FILE)
    message(FATAL_ERROR "FILE is required")
endif()
file(RPATH_REMOVE FILE "${FILE}")
