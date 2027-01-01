cmake_minimum_required(VERSION 3.21)

if(NOT DEFINED EXECUTABLE OR NOT EXISTS "${EXECUTABLE}")
    message(FATAL_ERROR "EXECUTABLE was not provided or does not exist")
endif()
if(NOT DEFINED DEPENDENCY_TOOL OR NOT EXISTS "${DEPENDENCY_TOOL}")
    message(FATAL_ERROR "A dependency inspection tool is required")
endif()

file(REMOVE_RECURSE "${PACKAGE_DIR}")
file(MAKE_DIRECTORY "${PACKAGE_DIR}/licenses")
file(COPY_FILE "${EXECUTABLE}" "${PACKAGE_DIR}/${EXECUTABLE_NAME}")

set(SYSTEM_DLL_NAMES
    kernel32.dll ntdll.dll user32.dll gdi32.dll advapi32.dll imm32.dll shell32.dll
    ole32.dll oleaut32.dll setupapi.dll version.dll winmm.dll shlwapi.dll
)

set(DISCOVERED_DLLS)

function(copy_resolved_dll DLL_NAME SEARCH_DIRS)
    string(TOLOWER "${DLL_NAME}" DLL_NAME_LOWER)
    foreach(SEARCH_DIR IN LISTS SEARCH_DIRS)
        if(EXISTS "${SEARCH_DIR}")
            file(GLOB_RECURSE DLL_CANDIDATES
                LIST_DIRECTORIES FALSE
                "${SEARCH_DIR}/*.dll"
            )
            foreach(CANDIDATE IN LISTS DLL_CANDIDATES)
                get_filename_component(CANDIDATE_NAME "${CANDIDATE}" NAME)
                string(TOLOWER "${CANDIDATE_NAME}" CANDIDATE_NAME_LOWER)
                if(CANDIDATE_NAME_LOWER STREQUAL DLL_NAME_LOWER)
                    if(NOT EXISTS "${PACKAGE_DIR}/${CANDIDATE_NAME}")
                        file(COPY_FILE "${CANDIDATE}" "${PACKAGE_DIR}/${CANDIDATE_NAME}")
                    endif()
                    set(DISCOVERED_DLLS ${DISCOVERED_DLLS} "${CANDIDATE}" PARENT_SCOPE)
                    return()
                endif()
            endforeach()
        endif()
    endforeach()
endfunction()

if(DEFINED DLL_FILES AND NOT DLL_FILES STREQUAL "")
    string(REPLACE "|" ";" DLL_LIST "${DLL_FILES}")
    foreach(DLL IN LISTS DLL_LIST)
        if(EXISTS "${DLL}")
            get_filename_component(DLL_NAME "${DLL}" NAME)
            file(COPY_FILE "${DLL}" "${PACKAGE_DIR}/${DLL_NAME}")
            list(APPEND DISCOVERED_DLLS "${DLL}")
        endif()
    endforeach()
endif()

set(SEARCH_DIRS)
if(DEFINED COMPILER_DIR AND EXISTS "${COMPILER_DIR}")
    list(APPEND SEARCH_DIRS "${COMPILER_DIR}")
endif()
if(DEFINED RUNTIME_DLL_DIRS)
    string(REPLACE "|" ";" RUNTIME_DIR_LIST "${RUNTIME_DLL_DIRS}")
    foreach(RUNTIME_DIR IN LISTS RUNTIME_DIR_LIST)
        if(EXISTS "${RUNTIME_DIR}")
            list(APPEND SEARCH_DIRS "${RUNTIME_DIR}")
        endif()
    endforeach()
endif()
if(DEFINED MSVC_REDIST_DIR AND EXISTS "${MSVC_REDIST_DIR}")
    list(APPEND SEARCH_DIRS "${MSVC_REDIST_DIR}")
endif()

set(INSPECTED_BINARIES "${EXECUTABLE}")
foreach(DLL IN LISTS DISCOVERED_DLLS)
    list(APPEND INSPECTED_BINARIES "${DLL}")
endforeach()

set(INDEX 0)
while(INDEX LESS 1000)
    list(LENGTH INSPECTED_BINARIES BINARY_COUNT)
    if(INDEX GREATER_EQUAL BINARY_COUNT)
        break()
    endif()

    list(GET INSPECTED_BINARIES ${INDEX} BINARY)
    math(EXPR INDEX "${INDEX} + 1")

    set(DEPENDENCY_NAMES)
    if(COMPILER_FRONTEND STREQUAL "GNU")
        execute_process(
            COMMAND "${DEPENDENCY_TOOL}" -p "${BINARY}"
            OUTPUT_VARIABLE DEPENDENCY_OUTPUT
            RESULT_VARIABLE DEPENDENCY_RESULT
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(NOT DEPENDENCY_RESULT EQUAL 0)
            message(FATAL_ERROR "Dependency inspection failed for ${BINARY}")
        endif()
        string(REGEX MATCHALL "DLL Name: [^\r\n]+" DLL_LINES "${DEPENDENCY_OUTPUT}")
        foreach(DLL_LINE IN LISTS DLL_LINES)
            string(REGEX REPLACE "^DLL Name: " "" DEPENDENCY_NAME "${DLL_LINE}")
            list(APPEND DEPENDENCY_NAMES "${DEPENDENCY_NAME}")
        endforeach()
    else()
        execute_process(
            COMMAND "${DEPENDENCY_TOOL}" /DEPENDENTS "${BINARY}"
            OUTPUT_VARIABLE DEPENDENCY_OUTPUT
            RESULT_VARIABLE DEPENDENCY_RESULT
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        if(NOT DEPENDENCY_RESULT EQUAL 0)
            message(FATAL_ERROR "Dependency inspection failed for ${BINARY}")
        endif()
        string(REGEX MATCHALL "[A-Za-z0-9_.+-]+\\.dll" DLL_NAMES "${DEPENDENCY_OUTPUT}")
        foreach(DEPENDENCY_NAME IN LISTS DLL_NAMES)
            list(APPEND DEPENDENCY_NAMES "${DEPENDENCY_NAME}")
        endforeach()
    endif()

        foreach(DEPENDENCY_NAME IN LISTS DEPENDENCY_NAMES)
            string(TOLOWER "${DEPENDENCY_NAME}" DEPENDENCY_NAME_LOWER)
            if(DEPENDENCY_NAME_LOWER STREQUAL "noname")
                continue()
            endif()
            if(DEPENDENCY_NAME_LOWER MATCHES "^api-ms-win-")
                continue()
            endif()
            if(DEPENDENCY_NAME_LOWER IN_LIST SYSTEM_DLL_NAMES)
                continue()
            endif()
            if(EXISTS "${PACKAGE_DIR}/${DEPENDENCY_NAME}")
                continue()
            endif()
            copy_resolved_dll("${DEPENDENCY_NAME}" "${SEARCH_DIRS}")
            if(EXISTS "${PACKAGE_DIR}/${DEPENDENCY_NAME}")
                list(APPEND INSPECTED_BINARIES "${PACKAGE_DIR}/${DEPENDENCY_NAME}")
            else()
                message(FATAL_ERROR "Required runtime dependency ${DEPENDENCY_NAME} was not found in compiler redistributable locations")
            endif()
        endforeach()
endwhile()

if(DEFINED IMGUI_LICENSE AND EXISTS "${IMGUI_LICENSE}")
    file(COPY_FILE "${IMGUI_LICENSE}" "${PACKAGE_DIR}/licenses/IMGUI_LICENSE.txt")
endif()
if(DEFINED SDL3_LICENSE AND EXISTS "${SDL3_LICENSE}")
    file(COPY_FILE "${SDL3_LICENSE}" "${PACKAGE_DIR}/licenses/SDL3_LICENSE.txt")
endif()

if(COMPILER_FRONTEND STREQUAL "GNU")
    if(DEFINED GCC_LICENSE_DIR AND EXISTS "${GCC_LICENSE_DIR}")
        foreach(LICENSE_NAME IN ITEMS COPYING.RUNTIME COPYING.LIB COPYING3 COPYING3.LIB)
            if(EXISTS "${GCC_LICENSE_DIR}/${LICENSE_NAME}")
                file(COPY_FILE "${GCC_LICENSE_DIR}/${LICENSE_NAME}" "${PACKAGE_DIR}/licenses/GCC_${LICENSE_NAME}")
            endif()
        endforeach()
    endif()
    if(DEFINED WINPTHREAD_LICENSE_DIR AND EXISTS "${WINPTHREAD_LICENSE_DIR}")
        foreach(LICENSE_NAME IN ITEMS COPYING COPYING.LIB LICENSE)
            if(EXISTS "${WINPTHREAD_LICENSE_DIR}/${LICENSE_NAME}")
                file(COPY_FILE "${WINPTHREAD_LICENSE_DIR}/${LICENSE_NAME}" "${PACKAGE_DIR}/licenses/WINPTHREAD_${LICENSE_NAME}")
            endif()
        endforeach()
    endif()
elseif(DEFINED MSVC_REDIST_DIR AND EXISTS "${MSVC_REDIST_DIR}")
    file(GLOB_RECURSE MSVC_LICENSE_CANDIDATES
        "${MSVC_REDIST_DIR}/LICENSE.txt"
        "${MSVC_REDIST_DIR}/license.txt"
        "${MSVC_REDIST_DIR}/LICENSE.rtf"
    )
    foreach(LICENSE_FILE IN LISTS MSVC_LICENSE_CANDIDATES)
        get_filename_component(LICENSE_NAME "${LICENSE_FILE}" NAME)
        file(COPY_FILE "${LICENSE_FILE}" "${PACKAGE_DIR}/licenses/MSVC_${LICENSE_NAME}")
        break()
    endforeach()
endif()

file(REMOVE "${ZIP_OUTPUT}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${ZIP_OUTPUT}" --format=zip .
    WORKING_DIRECTORY "${PACKAGE_DIR}"
    RESULT_VARIABLE ZIP_RESULT
)
if(NOT ZIP_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to create ${ZIP_OUTPUT}")
endif()
