cmake_minimum_required(VERSION 3.21)
project(Custom2DPhysicalEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

option(BUILD_APP "Build the SDL3/ImGui application" ON)
option(SDL3_USE_SYSTEM "Use an installed SDL3 package instead of FetchContent" OFF)

if(BUILD_APP)
    if(WIN32 AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++")
        set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -static-libgcc -static-libstdc++")
    endif()

    include(FetchContent)

    if(SDL3_USE_SYSTEM)
        find_package(SDL3 REQUIRED)
    else()
        set(SDL_SHARED ON CACHE BOOL "Build SDL3 as a shared library")
        set(SDL_TEST_LIBRARY OFF CACHE BOOL "Disable SDL3 test library")
        set(SDL_TESTS OFF CACHE BOOL "Disable SDL3 test targets")
        FetchContent_Declare(
            SDL3
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG release-3.4.10
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(SDL3)
    endif()

    add_executable(Custom2DPhysicalEngine
        src/main.cpp
        src/Physics.cpp
    )

    set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")

    target_include_directories(Custom2DPhysicalEngine PRIVATE
        src
        "${IMGUI_DIR}"
        "${IMGUI_DIR}/backends"
    )

    target_sources(Custom2DPhysicalEngine PRIVATE
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_demo.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp"
    )

    target_link_libraries(Custom2DPhysicalEngine PRIVATE SDL3::SDL3)

    if(MSVC)
        target_compile_definitions(Custom2DPhysicalEngine PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()

    if(WIN32)
        add_custom_command(TARGET Custom2DPhysicalEngine POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    $<TARGET_RUNTIME_DLLS:Custom2DPhysicalEngine>
                    "$<TARGET_FILE_DIR:Custom2DPhysicalEngine>"
            COMMAND_EXPAND_LISTS
        )

        set(WINDOWS_PACKAGE_DIR "${CMAKE_BINARY_DIR}/package/windows-x64")

        set(SDL3_LICENSE "")
        if(NOT SDL3_USE_SYSTEM)
            foreach(SDL3_LICENSE_CANDIDATE
                "${SDL3_SOURCE_DIR}/LICENSE.txt"
                "${SDL3_SOURCE_DIR}/LICENSE.md"
            )
                if(EXISTS "${SDL3_LICENSE_CANDIDATE}")
                    set(SDL3_LICENSE "${SDL3_LICENSE_CANDIDATE}")
                    break()
                endif()
            endforeach()
        endif()

        get_filename_component(CXX_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
        find_program(DEPENDENCY_TOOL_EXECUTABLE
            NAMES dumpbin.exe objdump.exe
            HINTS "${CXX_COMPILER_DIR}"
        )
        set(MSVC_REDIST_DIR "")
        if(DEFINED ENV{VCToolsRedistDir})
            set(MSVC_REDIST_X64 "$ENV{VCToolsRedistDir}/x64")
            if(EXISTS "${MSVC_REDIST_X64}")
                set(MSVC_REDIST_DIR "${MSVC_REDIST_X64}")
            endif()
        endif()
        set(GCC_LICENSE_DIR "")
        set(WINPTHREAD_LICENSE_DIR "")
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            get_filename_component(MINGW_PREFIX "${CXX_COMPILER_DIR}" DIRECTORY)
            set(GCC_LICENSE_DIR "${MINGW_PREFIX}/share/licenses/gcc-libs")
            set(WINPTHREAD_LICENSE_DIR "${MINGW_PREFIX}/share/licenses/libwinpthread")
            if(NOT EXISTS "${WINPTHREAD_LICENSE_DIR}")
                set(WINPTHREAD_LICENSE_DIR "${MINGW_PREFIX}/share/licenses/winpthreads")
            endif()
        endif()

        add_custom_target(package_windows_x64
            COMMAND "${CMAKE_COMMAND}"
                    "-DEXECUTABLE=$<TARGET_FILE:Custom2DPhysicalEngine>"
                    "-DEXECUTABLE_NAME=$<TARGET_FILE_NAME:Custom2DPhysicalEngine>"
                    "-DDLL_FILES=$<JOIN:$<TARGET_RUNTIME_DLLS:Custom2DPhysicalEngine>,|>"
                    "-DPACKAGE_DIR=${WINDOWS_PACKAGE_DIR}"
                    "-DZIP_OUTPUT=${CMAKE_BINARY_DIR}/Custom2DPhysicsEngine-windows-x64.zip"
                    "-DIMGUI_LICENSE=${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/LICENSE.txt"
                    "-DSDL3_LICENSE=${SDL3_LICENSE}"
                    "-DRUNTIME_DLL_DIRS=${CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES}"
                    "-DCOMPILER_DIR=${CXX_COMPILER_DIR}"
                    "-DCOMPILER_ID=${CMAKE_CXX_COMPILER_ID}"
                    "-DCOMPILER_FRONTEND=${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}"
                    "-DDEPENDENCY_TOOL=${DEPENDENCY_TOOL_EXECUTABLE}"
                    "-DMSVC_REDIST_DIR=${MSVC_REDIST_DIR}"
                    "-DGCC_LICENSE_DIR=${GCC_LICENSE_DIR}"
                    "-DWINPTHREAD_LICENSE_DIR=${WINPTHREAD_LICENSE_DIR}"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/PackageWindows.cmake"
            DEPENDS Custom2DPhysicalEngine
            VERBATIM
        )
    endif()
endif()

if(BUILD_TESTING)
    add_executable(physics_tests
        tests/PhysicsTests.cpp
        src/Physics.cpp
    )
    target_include_directories(physics_tests PRIVATE src)

    if(MSVC)
        target_compile_options(physics_tests PRIVATE /UNDEBUG)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(physics_tests PRIVATE -UNDEBUG)
    endif()

    enable_testing()
    add_test(NAME PhysicsValidation COMMAND physics_tests)
endif()
