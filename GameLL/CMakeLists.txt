cmake_minimum_required(VERSION 3.20)
project(GameLL LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SFML_ROOT "C:/SFML-2.6.1" CACHE PATH "Path to extracted SFML")

include_directories("${SFML_ROOT}/include")
link_directories("${SFML_ROOT}/lib")

file(GLOB_RECURSE GAMELL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
list(FILTER GAMELL_SOURCES EXCLUDE REGEX "/\\._[^/]*$")

add_executable(GameLL ${GAMELL_SOURCES}
        src/CraftManager.cpp
        src/CraftManager.h
        src/C_Inventory.cpp
        src/C_Inventory.h
        src/C_Inventory.h
        src/C_Type.cpp
        src/C_Type.h
        src/State_Examine.cpp
        src/State_Examine.h
        src/Anim_DirectionRows.cpp
        src/Anim_DirectionRows.h
        src/C_HP.cpp
        src/C_HP.h
        src/S_HP.cpp
        src/S_HP.h
        src/C_Weapon.cpp
        src/C_Weapon.h
        src/S_Weapon.cpp
        src/S_Weapon.h
        src/C_NPC.cpp
        src/C_NPC.h
        src/S_NPC.cpp
        src/S_NPC.h)

target_include_directories(GameLL PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dev"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Materials"
)

# Matches GameLL.vcxproj exactly: static SFML, same define, same extra
# dependency libs the static SFML libs need pulled in directly.
target_compile_definitions(GameLL PRIVATE SFML_STATIC)
target_compile_options(GameLL PRIVATE /showIncludes)

set(SFML_MODULES graphics window system audio network)
foreach(mod ${SFML_MODULES})
    target_link_libraries(GameLL PRIVATE
        debug sfml-${mod}-s-d
        optimized sfml-${mod}-s
    )
endforeach()

if(WIN32)
    target_link_libraries(GameLL PRIVATE
        opengl32 freetype winmm gdi32 openal32
        flac vorbisenc vorbisfile vorbis ogg
        ws2_32 shlwapi
    )
    # Matches the .vcxproj's Windows-subsystem-with-console-main trick.
    target_link_options(GameLL PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
endif()

# Matches Visual Studio's old default $(ProjectDir) working directory,
# so Utils::GetWorkingDirectory() + relative paths (Assets/..., nav/..., src/Materials/...)
# keep resolving the same way they did under VS.
set_target_properties(GameLL PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")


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

# Display discovered test source files
message(STATUS "Unit test sources: ${UNIT_TEST_SOURCES}")

add_executable(GameLLUnitTests
        ${UNIT_TEST_SOURCES}
        src/C_SoundEmitter.cpp
        src/C_HP.cpp
)

target_include_directories(GameLLUnitTests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/dev"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Materials"
)

target_compile_definitions(
        GameLLUnitTests PRIVATE SFML_STATIC
)

get_target_property(
        GAMELL_TEST_LIBRARIES
        GameLL
        LINK_LIBRARIES
)

target_link_libraries(GameLLUnitTests PRIVATE
        GTest::gtest_main
        ${GAMELL_TEST_LIBRARIES}
)

include(GoogleTest)

gtest_discover_tests(GameLLUnitTests
        PROPERTIES LABELS "unit"
)