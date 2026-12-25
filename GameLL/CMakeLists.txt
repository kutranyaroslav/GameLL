cmake_minimum_required(VERSION 3.20)
project(GameLL LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ============================================================
# OpenBone
# ============================================================
set(OPENBONE_WITH_SCRIPTS OFF CACHE BOOL "" FORCE)
set(OPENBONE_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(OPENBONE_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(OPENBONE_INSTALL OFF CACHE BOOL "" FORCE)
set(OPENBONE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(OPENBONE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

add_subdirectory(
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/OpenBone/runtimes/cpp"
        "${CMAKE_CURRENT_BINARY_DIR}/openbone"
)

# ============================================================
# GameLL build options
# ============================================================
option(GAMELL_BUILD_TESTS "Build the unit and integration tests (downloads googletest)" ON)
option(GAMELL_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)
option(GAMELL_PROFILE "Enable Tracy instrumentation in GameLL" OFF)

# ============================================================
# Tracy Profiler (local git clone)
# ============================================================
# Expected location: GameLL/ThirdParty/tracy/CMakeLists.txt
# If cloned elsewhere, pass -DGAMELL_TRACY_DIR=path/to/tracy
set(GAMELL_TRACY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/tracy"
        CACHE PATH "Path to the cloned Tracy repository")

if(GAMELL_PROFILE)
    # CLion can clone into tracy/tracy. Preserve an explicit path and existing caches.
    if(NOT EXISTS "${GAMELL_TRACY_DIR}/CMakeLists.txt" AND
       EXISTS "${GAMELL_TRACY_DIR}/tracy/CMakeLists.txt")
        set(GAMELL_TRACY_DIR "${GAMELL_TRACY_DIR}/tracy")
    endif()
    if(NOT EXISTS "${GAMELL_TRACY_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
                "Tracy not found in '${GAMELL_TRACY_DIR}'. Set GAMELL_TRACY_DIR to your cloned Tracy directory.")
    endif()

    set(TRACY_ENABLE ON CACHE BOOL "Enable Tracy profiling" FORCE)
    set(TRACY_ON_DEMAND ON CACHE BOOL "Only collect after profiler connects" FORCE)
    set(TRACY_STATIC ON CACHE BOOL "Build Tracy as a static library" FORCE)
    add_subdirectory("${GAMELL_TRACY_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/tracy")
    message(STATUS "GameLL Tracy profiling: enabled (${GAMELL_TRACY_DIR})")
else()
    message(STATUS "GameLL Tracy profiling: disabled")
endif()

# ============================================================
# SFML
# ============================================================
if(WIN32)
    # Windows: the prebuilt static SFML 2.6.1 from sfml-dev.org, as in GameLL.vcxproj.
    set(SFML_ROOT "C:/SFML-2.6.1" CACHE PATH "Path to extracted SFML")
    include_directories("${SFML_ROOT}/include")
    link_directories("${SFML_ROOT}/lib")
else()
    # Linux/macOS: the system SFML (e.g. apt install libsfml-dev, brew install sfml@2).
    find_package(SFML 2.5 COMPONENTS graphics window system audio network REQUIRED)
endif()

# ============================================================
# Source files
# ============================================================
file(GLOB_RECURSE GAMELL_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
list(FILTER GAMELL_SOURCES EXCLUDE REGEX "/\\._[^/]*$")

set(GAMELL_MAIN "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
        src/Environment/EnvironmentTypes.h
        src/Environment/EnvironmentTypes.h
        src/Environment/EnvironmentContext.h
        src/Environment/TensionManager.cpp
        src/Environment/TensionManager.h
        src/Environment/TensionManager.cpp
        src/Environment/TensionManager.cpp
        src/Environment/Room/RoomTypes.h
        src/Environment/Room/RoomStateManager.cpp
        src/Environment/Room/RoomStateManager.h
        src/Environment/Director/DirectorTypes.h
        src/Environment/Director/EnvironMentDirector.cpp
        src/Environment/Director/EnvironMentDirector.h
        src/Environment/Director/EnvironMentDirector.cpp
        src/Environment/Events/EventTypes.h
        src/Environment/Events/IEnvironmentEventHandler.h
        src/Environment/Events/EnvironmentEventManager.cpp
        src/Environment/Events/EnvironmentEventManager.h
        src/Environment/Lifecycle/EventLifecycle.h
        src/Environment/Lifecycle/EventLifecycleFSM.cpp
        src/Environment/Lifecycle/EventLifecycleFSM.h)
set(OPENBONE_SMOKE "${CMAKE_CURRENT_SOURCE_DIR}/src/OpenBoneLoadSmoke.cpp")
list(REMOVE_ITEM GAMELL_SOURCES
        "${GAMELL_MAIN}"
        "${OPENBONE_SMOKE}"
)

option(GAMELL_ENABLE_3D "Enable GameLL 3D model support" ON)
option(GAMELL_TRACY "Instrument 3D code with an installed Tracy client" OFF)
if(NOT GAMELL_ENABLE_3D)
    list(FILTER GAMELL_SOURCES EXCLUDE REGEX "/Model3D/")
endif()

# ============================================================
# Engine library
# ============================================================
add_library(GameLLCore STATIC ${GAMELL_SOURCES})
# WIC is built into Windows. Other platforms can use libpng when available.
# Keep the optional decoder private to avoid recompiling the entire engine.
if(NOT WIN32)
    find_package(PNG 1.6 QUIET)
    if(PNG_FOUND)
        set_property(SOURCE src/TextureManager.cpp APPEND PROPERTY COMPILE_DEFINITIONS GAMELL_HAS_PNG)
        target_link_libraries(GameLLCore PRIVATE PNG::PNG)
    endif()
endif()

if(GAMELL_ENABLE_3D)
    include(FetchContent)
    FetchContent_Declare(cgltf GIT_REPOSITORY https://github.com/jkuhlmann/cgltf.git
        GIT_TAG 360db1a95480fe102ae9c69b27c5d101167ff5ba SOURCE_SUBDIR headers_only)
    FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 0af55ccecd98d4e5a8d1fad7de25ba429d60e863 SOURCE_SUBDIR headers_only)
    FetchContent_MakeAvailable(cgltf glm)
    find_package(OpenGL REQUIRED)
    target_include_directories(GameLLCore SYSTEM PUBLIC "${glm_SOURCE_DIR}" PRIVATE "${cgltf_SOURCE_DIR}")
    target_compile_definitions(GameLLCore PUBLIC GAMELL_ENABLE_3D=1)
    target_link_libraries(GameLLCore PUBLIC OpenGL::GL)
    if(GAMELL_TRACY)
        find_package(Tracy CONFIG REQUIRED)
        target_compile_definitions(GameLLCore PRIVATE GAMELL_TRACY TRACY_ENABLE)
        target_link_libraries(GameLLCore PRIVATE Tracy::TracyClient)
    endif()
endif()

find_package(Threads REQUIRED)
target_link_libraries(GameLLCore PUBLIC
        Threads::Threads
        openbone::openbone
)

target_include_directories(GameLLCore PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/dev"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Materials"
)

if(GAMELL_PROFILE)
    # PUBLIC: profiling macros are available both to engine and main.cpp.
    # GameLL and tests inherit TracyClient through GameLLCore.
    target_link_libraries(GameLLCore PUBLIC Tracy::TracyClient)
    if(WIN32)
        target_link_libraries(GameLLCore PRIVATE psapi)
    endif()
endif()

if(WIN32)
    target_compile_definitions(GameLLCore PUBLIC SFML_STATIC)
    set(SFML_MODULES graphics window system audio network)
    foreach(mod ${SFML_MODULES})
        target_link_libraries(GameLLCore PUBLIC
                debug sfml-${mod}-s-d
                optimized sfml-${mod}-s
        )
    endforeach()
    target_link_libraries(GameLLCore PUBLIC
            opengl32 freetype winmm gdi32 openal32
            flac vorbisenc vorbisfile vorbis ogg
            ws2_32
    )
else()
    target_link_libraries(GameLLCore PUBLIC
            sfml-graphics sfml-window sfml-system sfml-audio sfml-network
    )
endif()

if(MSVC)
    # Sources are UTF-8 (Russian comments and text): without /utf-8 MSVC reads
    # them in the system code page.
    target_compile_options(GameLLCore PUBLIC /utf-8)
    # Compile the files of each target in parallel (Visual Studio builds them one by
    # one otherwise).
    target_compile_options(GameLLCore PRIVATE /MP)
endif()

if(GAMELL_SANITIZE AND NOT MSVC)
    target_compile_options(GameLLCore PUBLIC
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
    )
    target_link_options(GameLLCore PUBLIC -fsanitize=address,undefined)
endif()

# ============================================================
# Game executable
# ============================================================
add_executable(GameLL "${GAMELL_MAIN}")
target_link_libraries(GameLL PRIVATE GameLLCore)

if(MSVC)
    target_compile_options(GameLL PRIVATE /MP)
endif()

if(WIN32)
    # Matches the .vcxproj's Windows-subsystem-with-console-main trick.
    target_link_options(GameLL PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()

# Matches Visual Studio's old default $(ProjectDir) working directory,
# so Utils::GetWorkingDirectory() + relative paths (Assets/..., nav/..., src/Materials/...)
# keep resolving the same way they did under VS.
set_target_properties(GameLL PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# ============================================================
# Unit and integration tests
# ============================================================
if(GAMELL_BUILD_TESTS)
    enable_testing()

    include(FetchContent)

    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
    )

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

    FetchContent_MakeAvailable(googletest)

    file(GLOB_RECURSE UNIT_TEST_SOURCES CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/Unit/*.cpp"
    )

    file(GLOB_RECURSE INTEGRATION_TEST_SOURCES CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/Integration/*.cpp"
    )

    # macOS writes AppleDouble metadata on shared Windows volumes.
    list(FILTER UNIT_TEST_SOURCES EXCLUDE REGEX "/\\._[^/]*$")
    list(FILTER INTEGRATION_TEST_SOURCES EXCLUDE REGEX "/\\._[^/]*$")

    add_executable(GameLLUnitTests ${UNIT_TEST_SOURCES})

    target_link_libraries(GameLLUnitTests PRIVATE
            GameLLCore
            GTest::gtest_main
    )

    # Some tests read nav/*.cfg through Utils::GetWorkingDirectory(), which (like the
    # game) expects the executable one folder below GameLL/, e.g. GameLL/cmake-build-debug/.
    set_target_properties(GameLLUnitTests PROPERTIES
            VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    include(GoogleTest)

    gtest_discover_tests(GameLLUnitTests
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            DISCOVERY_MODE PRE_TEST
            DISCOVERY_TIMEOUT 90
            PROPERTIES LABELS "unit"
    )

    add_executable(GameLLIntegrationTests ${INTEGRATION_TEST_SOURCES})


    target_link_libraries(GameLLIntegrationTests PRIVATE
            GameLLCore
            GTest::gtest_main
    )
    set_target_properties(GameLLIntegrationTests PROPERTIES
            VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    gtest_discover_tests(GameLLIntegrationTests
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            DISCOVERY_MODE PRE_TEST
            DISCOVERY_TIMEOUT 90
            PROPERTIES LABELS "integration"
    )

    if(MSVC)
        target_compile_options(GameLLUnitTests PRIVATE /MP)
        target_compile_options(GameLLIntegrationTests PRIVATE /MP)
    endif()
endif()

# Existing opt-in lighting benchmark.
add_executable(GameLLLightingBench EXCLUDE_FROM_ALL benchmarks/LightingBench.cpp)
target_link_libraries(GameLLLightingBench PRIVATE GameLLCore)

if(GAMELL_ENABLE_3D AND GAMELL_BUILD_TESTS)
    add_executable(GameLL3DBench probes/Model3DBench.cpp)
    target_link_libraries(GameLL3DBench PRIVATE GameLLCore)
    if(GAMELL_TRACY)
        target_compile_definitions(GameLL3DBench PRIVATE GAMELL_TRACY)
        target_link_libraries(GameLL3DBench PRIVATE Tracy::TracyClient)
    endif()
endif()
