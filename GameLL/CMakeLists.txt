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

# Everything except main.cpp goes into one static library, so the game and the
# unit tests link exactly the same engine code.
set(GAMELL_MAIN "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
list(REMOVE_ITEM GAMELL_SOURCES "${GAMELL_MAIN}")

add_library(GameLLCore STATIC ${GAMELL_SOURCES})

target_include_directories(GameLLCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dev"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Materials"
)

# Matches GameLL.vcxproj exactly: static SFML, same define, same extra
# dependency libs the static SFML libs need pulled in directly.
target_compile_definitions(GameLLCore PUBLIC SFML_STATIC)
if(MSVC)
    target_compile_options(GameLLCore PRIVATE /showIncludes)
endif()

set(SFML_MODULES graphics window system audio network)
foreach(mod ${SFML_MODULES})
    target_link_libraries(GameLLCore PUBLIC
        debug sfml-${mod}-s-d
        optimized sfml-${mod}-s
    )
endforeach()

if(WIN32)
    target_link_libraries(GameLLCore PUBLIC
        opengl32 freetype winmm gdi32 openal32
        flac vorbisenc vorbisfile vorbis ogg
        ws2_32 shlwapi
    )
endif()

add_executable(GameLL "${GAMELL_MAIN}")
target_link_libraries(GameLL PRIVATE GameLLCore)

if(WIN32)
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

add_executable(GameLLUnitTests ${UNIT_TEST_SOURCES})

target_link_libraries(GameLLUnitTests PRIVATE
        GameLLCore
        GTest::gtest_main
)

# Some tests read nav/*.cfg through Utils::GetWorkingDirectory(), which (like the
# game) expects the executable one folder below GameLL/, e.g. GameLL/cmake-build-debug/.
set_target_properties(GameLLUnitTests PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

include(GoogleTest)

gtest_discover_tests(GameLLUnitTests
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        PROPERTIES LABELS "unit"
)

add_executable(GameLLIntegrationTests
        tests/Integration/DeadStateTest.cpp
)

target_link_libraries(GameLLIntegrationTests PRIVATE
        GameLLCore
        GTest::gtest_main
)

gtest_discover_tests(GameLLIntegrationTests
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        PROPERTIES LABELS "integration"
)