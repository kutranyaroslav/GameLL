cmake_minimum_required(VERSION 3.20)
project(GameLL LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(GAMELL_BUILD_TESTS "Build the unit and integration tests (downloads googletest)" ON)
option(GAMELL_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)

if(WIN32)
    # Windows: the prebuilt static SFML 2.6.1 from sfml-dev.org, as in GameLL.vcxproj.
    set(SFML_ROOT "C:/SFML-2.6.1" CACHE PATH "Path to extracted SFML")
    include_directories("${SFML_ROOT}/include")
    link_directories("${SFML_ROOT}/lib")
else()
    # Linux/macOS: the system SFML (e.g. apt install libsfml-dev, brew install sfml@2).
    find_package(SFML 2.5 COMPONENTS graphics window system audio network REQUIRED)
endif()

file(GLOB_RECURSE GAMELL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
list(FILTER GAMELL_SOURCES EXCLUDE REGEX "/\\._[^/]*$")

# Everything except main.cpp goes into one static library, so the game and the
# unit tests link exactly the same engine code.
set(GAMELL_MAIN "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
list(REMOVE_ITEM GAMELL_SOURCES "${GAMELL_MAIN}")

add_library(GameLLCore STATIC ${GAMELL_SOURCES})

find_package(Threads REQUIRED)
target_link_libraries(GameLLCore PUBLIC Threads::Threads)

target_include_directories(GameLLCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/dev"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/Materials"
)

# Matches GameLL.vcxproj exactly: static SFML, same define, same extra
# dependency libs the static SFML libs need pulled in directly.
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
        sfml-graphics sfml-window sfml-system sfml-audio sfml-network)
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
    target_compile_options(GameLLCore PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(GameLLCore PUBLIC -fsanitize=address,undefined)
endif()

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
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")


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

    add_executable(GameLLIntegrationTests ${INTEGRATION_TEST_SOURCES})

    set_target_properties(GameLLIntegrationTests PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

    target_link_libraries(GameLLIntegrationTests PRIVATE
            GameLLCore
            GTest::gtest_main
    )

    gtest_discover_tests(GameLLIntegrationTests
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            PROPERTIES LABELS "integration"
    )

    if(MSVC)
        target_compile_options(GameLLUnitTests PRIVATE /MP)
        target_compile_options(GameLLIntegrationTests PRIVATE /MP)
    endif()
endif()
