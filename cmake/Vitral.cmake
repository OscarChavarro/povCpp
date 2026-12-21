# Vitral (https://github.com/OscarChavarro/vitral), the toolkit this project
# is built on, is not copied into this repository: its modules are built from
# a checkout of Vitral, VITRAL_HOME.
#
#   VITRAL_HOME   -DVITRAL_HOME=<folder>, or the environment variable
#                 VITRAL_HOME, or by default ~/VITRAL/vitral
#
# vitral_checkout(<folder>...) makes sure that the checkout holds the given
# folders of the repository (cpp/base, pkgs, ...):
#
# - A missing VITRAL_HOME is cloned there with git, as a partial clone that
#   only checks out the folders that are asked for (about 25 MB instead of the
#   whole repository).
# - In a checkout made that way, the folders that are missing are added to it.
# - Any other checkout is used as it is. It is never fetched, pulled or moved
#   to another commit, so the working copy of a Vitral developer can be used.
#
# VITRAL_VERSION, in the root of this project, holds the commit of Vitral this
# project was last built with. A checkout that does not contain it gets a
# warning (update it with git -C <VITRAL_HOME> pull).
#
# vitral_add_module(<module>) builds cpp/<module> of the checkout in
# <build>/vitral/<module>, and writes its library in
# VITRAL_LIBRARY_OUTPUT_DIRECTORY, never in the checkout.

set(VITRAL_GIT_URL "https://github.com/OscarChavarro/vitral.git" CACHE STRING
    "Git repository that VITRAL_HOME is cloned from when it does not exist")

if(NOT VITRAL_HOME)
    if(NOT "$ENV{VITRAL_HOME}" STREQUAL "")
        set(VITRAL_HOME "$ENV{VITRAL_HOME}")
    elseif(NOT "$ENV{HOME}" STREQUAL "")
        set(VITRAL_HOME "$ENV{HOME}/VITRAL/vitral")
    else()
        set(VITRAL_HOME "$ENV{USERPROFILE}/VITRAL/vitral")
    endif()
endif()
file(TO_CMAKE_PATH "${VITRAL_HOME}" VITRAL_HOME)
get_filename_component(VITRAL_HOME "${VITRAL_HOME}" ABSOLUTE)

if(NOT VITRAL_VERSION_FILE)
    set(VITRAL_VERSION_FILE "${CMAKE_SOURCE_DIR}/VITRAL_VERSION")
endif()
if(NOT VITRAL_LIBRARY_OUTPUT_DIRECTORY)
    if(CMAKE_LIBRARY_OUTPUT_DIRECTORY)
        set(VITRAL_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
    else()
        set(VITRAL_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/vitral/lib")
    endif()
endif()

find_package(Git REQUIRED)

function(_vitral_git directory)
    execute_process(COMMAND "${GIT_EXECUTABLE}" ${ARGN}
        WORKING_DIRECTORY "${directory}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE output)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Vitral: git ${ARGN} failed in ${directory}:\n${output}\n"
                            "Clone ${VITRAL_GIT_URL} by hand and give its folder with "
                            "-DVITRAL_HOME=<folder> or the environment variable VITRAL_HOME.")
    endif()
endfunction()

function(_vitral_missing_folders out)
    set(missing "")
    foreach(folder ${ARGN})
        if(NOT EXISTS "${VITRAL_HOME}/${folder}")
            list(APPEND missing "${folder}")
        endif()
    endforeach()
    set(${out} "${missing}" PARENT_SCOPE)
endfunction()

function(vitral_checkout)
    _vitral_missing_folders(missing ${ARGN})
    if(missing AND NOT EXISTS "${VITRAL_HOME}")
        message(STATUS "Vitral: cloning ${VITRAL_GIT_URL} into ${VITRAL_HOME}")
        get_filename_component(parent "${VITRAL_HOME}" DIRECTORY)
        file(MAKE_DIRECTORY "${parent}")
        _vitral_git("${parent}" clone --filter=blob:none --sparse "${VITRAL_GIT_URL}" "${VITRAL_HOME}")
        _vitral_git("${VITRAL_HOME}" sparse-checkout init --cone)
        _vitral_git("${VITRAL_HOME}" sparse-checkout set ${ARGN})
    elseif(missing)
        execute_process(COMMAND "${GIT_EXECUTABLE}" config --get core.sparseCheckout
            WORKING_DIRECTORY "${VITRAL_HOME}"
            OUTPUT_VARIABLE sparse
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        if(NOT sparse STREQUAL "true")
            message(FATAL_ERROR "Vitral: ${VITRAL_HOME} has no ${missing}. Give the folder of a "
                                "checkout of ${VITRAL_GIT_URL} with -DVITRAL_HOME=<folder> or the "
                                "environment variable VITRAL_HOME.")
        endif()
        message(STATUS "Vitral: adding ${missing} to the checkout ${VITRAL_HOME}")
        _vitral_git("${VITRAL_HOME}" sparse-checkout add ${missing})
    endif()
    _vitral_missing_folders(missing ${ARGN})
    if(missing)
        message(FATAL_ERROR "Vitral: ${VITRAL_HOME} has no ${missing}")
    endif()

    get_property(reported GLOBAL PROPERTY VITRAL_CHECKOUT_REPORTED)
    if(reported)
        return()
    endif()
    set_property(GLOBAL PROPERTY VITRAL_CHECKOUT_REPORTED TRUE)
    execute_process(COMMAND "${GIT_EXECUTABLE}" log -1 --format=%h\ %s
        WORKING_DIRECTORY "${VITRAL_HOME}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE head
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(NOT result EQUAL 0)
        message(STATUS "Vitral: ${VITRAL_HOME} (not a git checkout)")
        return()
    endif()
    message(STATUS "Vitral: ${VITRAL_HOME} at ${head}")
    if(EXISTS "${VITRAL_VERSION_FILE}")
        file(STRINGS "${VITRAL_VERSION_FILE}" version LIMIT_COUNT 1)
        string(STRIP "${version}" version)
        execute_process(COMMAND "${GIT_EXECUTABLE}" merge-base --is-ancestor "${version}" HEAD
            WORKING_DIRECTORY "${VITRAL_HOME}"
            RESULT_VARIABLE result
            OUTPUT_QUIET
            ERROR_QUIET)
        if(NOT result EQUAL 0)
            message(WARNING "Vitral: the checkout ${VITRAL_HOME} does not contain ${version}, the commit "
                            "of Vitral this project was last built with (VITRAL_VERSION). Update it with "
                            "git -C ${VITRAL_HOME} pull.")
        endif()
    endif()
endfunction()

function(vitral_add_module module)
    if(module STREQUAL "base")
        set(VITRAL_BASE_ISOLATED_OUTPUT ON CACHE BOOL "Keep base artifacts inside the caller's build tree" FORCE)
    endif()
    add_subdirectory("${VITRAL_HOME}/cpp/${module}" "${CMAKE_BINARY_DIR}/vitral/${module}")
    set_target_properties(vitral_${module} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${VITRAL_LIBRARY_OUTPUT_DIRECTORY}")
endfunction()
