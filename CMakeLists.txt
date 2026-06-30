cmake_minimum_required(VERSION 3.10)
if(POLICY CMP0074)
    cmake_policy(SET CMP0074 NEW)
endif()
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

project(Genji-Monogatari)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static runtime on Windows for self-contained exe
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Link Time Optimization for Release builds
include(CheckIPOSupported)
check_ipo_supported(RESULT GENJI_IPO_SUPPORTED OUTPUT GENJI_IPO_ERROR)
if(GENJI_IPO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
endif()

# Release build optimizations function
function(genji_apply_release_optimizations target_name)
    if(MSVC)
        target_compile_options(
            ${target_name}
            PRIVATE "/MP"
                $<$<CONFIG:Release>:/O2 /Oi /Gy /Gw /GL>
        )
        target_link_options(
            ${target_name}
            PRIVATE "/NOIMPLIB" "/NOEXP" "/INCREMENTAL:NO"
                $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(
            ${target_name}
            PRIVATE
                $<$<CONFIG:Release>:-O2 -ffunction-sections -fdata-sections>
        )
        target_link_options(
            ${target_name}
            PRIVATE
                $<$<CONFIG:Release>:-Wl,--gc-sections>
        )
    endif()
endfunction()

# Windows-only project
if(NOT WIN32)
    message(FATAL_ERROR "Genji-Monogatari is a Windows-only application")
endif()

# Setup vcpkg for Windows static dependencies
if(NOT DEFINED VCPKG_ROOT)
    if(DEFINED ENV{VCPKG_ROOT})
        set(VCPKG_ROOT "$ENV{VCPKG_ROOT}")
    else()
        set(VCPKG_ROOT "C:/vcpkg")
    endif()
endif()

if(NOT DEFINED VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET "x64-windows-static" CACHE STRING "vcpkg triplet for static linking")
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "vcpkg toolchain file")
endif()

# Add vcpkg prefix paths
list(APPEND CMAKE_PREFIX_PATH "${VCPKG_ROOT}/installed/${VCPKG_TARGET_TRIPLET}/share")

# Find wxWidgets - static linking
set(wxWidgets_USE_STATIC ON)
find_package(wxWidgets REQUIRED COMPONENTS core base HINTS "${VCPKG_ROOT}/installed/${VCPKG_TARGET_TRIPLET}/share/cmake")
include(${wxWidgets_USE_FILE})

# Create main executable - WIN32 hides console window
add_executable(genji-monogatari WIN32
    src/main.cpp
    src/ui/MainFrame.cpp
    src/snowflake/SnowflakeConnection.cpp
    res/app.rc
)

# Include directories
target_include_directories(genji-monogatari PRIVATE
    src
    src/ui
    src/snowflake
    ${wxWidgets_INCLUDE_DIRS}
)

# Link libraries
target_link_libraries(genji-monogatari PRIVATE
    ${wxWidgets_LIBRARIES}
    ws2_32
    winhttp
)

# Compile definitions
target_compile_definitions(genji-monogatari PRIVATE
    wxUSE_GUI=1
    _WINDOWS
)

# Apply release optimizations
genji_apply_release_optimizations(genji-monogatari)

# Set output directory
set_target_properties(genji-monogatari PROPERTIES
    OUTPUT_NAME "genji-monogatari"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

# Windows resource file
if(WIN32)
    set_source_files_properties(
        res/app.rc
        PROPERTIES
        LANGUAGE RC
        COMPILE_FLAGS "/l 0x409 /r"
    )
endif()

# Disable console for Release builds
if(MSVC)
    set_target_properties(genji-monogatari PROPERTIES
        LINK_FLAGS_RELEASE "/SUBSYSTEM:WINDOWS"
    )
endif()

# Display build info
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "vcpkg Root: ${VCPKG_ROOT}")
message(STATUS "vcpkg Triplet: ${VCPKG_TARGET_TRIPLET}")
message(STATUS "wxWidgets Found: ${wxWidgets_FOUND}")
message(STATUS "Static Linking: ON")
message(STATUS "IPO Supported: ${GENJI_IPO_SUPPORTED}")
