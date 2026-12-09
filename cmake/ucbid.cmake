# Helpers shared by every UCBID target.

# Warnings for UCBID's own code (never for fetched dependencies).
function(ucbid_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8 /Zc:__cplusplus)
        if(UCBID_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor)
        if(UCBID_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()

# One module of DESIGN.md §16.2: a static library ucbid_<name>, its headers included as "name/x.hpp".
function(ucbid_module name)
    add_library(ucbid_${name} STATIC ${ARGN})
    target_include_directories(ucbid_${name} PUBLIC ${PROJECT_SOURCE_DIR}/src)
    target_compile_features(ucbid_${name} PUBLIC cxx_std_20)
    ucbid_warnings(ucbid_${name})
endfunction()

# A fetched dependency must be the exact commit it is pinned to (as in Potentia's Sieve): a moved tag
# stops the configure rather than building something nobody has checked.
function(ucbid_pinned name dir commit)
    find_package(Git QUIET)
    if(GIT_FOUND AND EXISTS "${dir}/.git")
        execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${dir}" rev-parse HEAD
                        OUTPUT_VARIABLE head OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE failed ERROR_QUIET)
        if(NOT failed AND NOT head STREQUAL commit)
            message(FATAL_ERROR "${name}: fetched commit ${head}, but UCBID is pinned to ${commit}. Its tag may "
                                "have moved: check the source, then update the pin.")
        endif()
    endif()
endfunction()
