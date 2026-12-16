cmake_minimum_required(VERSION 3.25)

# This tells cmake we have goodies in the /cmake folder
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include (PamplejuceVersion)

# Modern concise way to add dependencies to your project
include (CPM)

# Configures universal binaries and decides which version of macOS to support
include(PamplejuceMacOS)

# Raised from the 10.14 the shared cmake module asks for. This is following the release of macOS 27 Golden Gate
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Support macOS down to Big Sur" FORCE)

# Couple tweaks that IMO should be JUCE defaults
include(JUCEDefaults)

# Change me!
# This is the internal name of the project and the name of JUCE's shared code target
# Note: This cannot have spaces (it may be 2024, but you can't have it all!)
# Worry not, JUCE's PRODUCT_NAME can have spaces (and is what DAWs display)
set(PROJECT_NAME "AURA")

# Worry not, JUCE's PRODUCT_NAME can have spaces (and is what DAWs will display)
# You can also just have it be the same thing as PROJECT_NAME
# You may want to append the major version on the end of this (and PROJECT_NAME) ala:
#   set(PROJECT_NAME "MyPlugin_v${MAJOR_VERSION}")
# Doing so enables major versions to show up in IDEs and DAWs as separate plugins
# allowing you to change parameters and behavior without breaking existing user projects
set(PRODUCT_NAME "AURA")

# Change me! Used for the MacOS bundle name and Installers
set(COMPANY_NAME "Celine Audio")

# Change me! Used for the MacOS bundle identifier (and signing)
set(BUNDLE_ID "com.celineaudio.aura")

# AU is only built on macOS -- JUCE skips it elsewhere -- so the same list works
# on every platform. LV2 is what Linux hosts (Ardour, Carla, Reaper) want. AAX is
# built on macOS and Windows only, and needs a PACE signature applied with Avid's
# wraptool before a shipping Pro Tools will list it -- an unwrapped build loads in a
# Pro Tools Developer build and nowhere else. Without an Avid licence to sign it,
# it is built, so the code keeps compiling for the day there is one, and shipped
# nowhere: no archive, disk image or installer carries it. CLAP is added below, by
# clap-juce-extensions rather than by this list.
set(FORMATS AAX AU VST3 LV2)

# Force JUCE to work with sccache
# instruct MSVC to embed debug info (/Z7) instead of emitting a .pdb
set(CMAKE_POLICY_DEFAULT_CMP0141        NEW      CACHE STRING "" FORCE)
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded CACHE STRING "" FORCE)

# For simplicity, the name of the CMake project is also the name of the target
project(${PROJECT_NAME} VERSION ${CURRENT_VERSION})

# Log build environment info (after project() so compiler info is available)
include(PamplejuceLog)

# JUCE is setup as a submodule in the /JUCE folder
# Locally, you must run `git submodule update --init --recursive` once
# and later `git submodule update --remote --merge` to keep it up to date
# On Github Actions, this is done as a part of actions/checkout
add_subdirectory(JUCE)

# Add CLAP format
add_subdirectory(modules/clap-juce-extensions EXCLUDE_FROM_ALL)

# Add any other modules you want modules here, before the juce_add_plugin call
# juce_add_module(modules/my_module)

# See `docs/CMake API.md` in the JUCE repo for all config options
juce_add_plugin("${PROJECT_NAME}"
    # Bundle icon, shown wherever a host or the Finder displays the plug-in
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icon.png"

    # Change me!
    COMPANY_NAME "${COMPANY_NAME}"
    BUNDLE_ID "${BUNDLE_ID}"

    # On MacOS, plugin is copied to /Users/yourname/Library/Audio/Plug-Ins/
    COPY_PLUGIN_AFTER_BUILD FALSE

    # Change me!
    # A four-character plugin id
    # First character MUST be uppercase for AU formats
    PLUGIN_MANUFACTURER_CODE Celi

    # Change me!
    # A unique four-character plugin id
    # Note: this must have at least one upper-case character
    PLUGIN_CODE CEN2
    LV2URI "https://github.com/Celine-audio/Aura"
    LV2_PLUGIN_CLASS EQPlugin

    FORMATS "${FORMATS}"

    VST3_CATEGORIES Fx EQ
    AAX_CATEGORY EQ

    # The name of your final executable
    # This is how it's listed in the DAW
    # This can be different from PROJECT_NAME and can have spaces!
    # You might want to use v${MAJOR_VERSION} here once you go to v2...
    # Linux only: without curl, JUCE's Linux networking speaks plain http, and the
    # update check is https.
    NEEDS_CURL TRUE

    PRODUCT_NAME "${PRODUCT_NAME}")

# This lets us use our code in both the JUCE targets and our Test target
# Without running into ODR violations
add_library(SharedCode INTERFACE)

# audio-effect has to stay first -- clap-juce-extensions reads the head of this list to
# decide what kind of plugin it is building. What follows is the shelf a host files it
# on, and then the layouts it actually handles: both, since it takes mono in and mono
# out as readily as stereo.
clap_juce_extensions_plugin(TARGET "${PROJECT_NAME}"
    CLAP_ID "${BUNDLE_ID}"
    CLAP_FEATURES audio-effect equalizer mono stereo)

# Enable fast math, C++20 and a few other target defaults
include(SharedCodeDefaults)


# Manually list all .h and .cpp files for the plugin
# If you are like me, you'll use globs for your sanity.
# Just ensure you employ CONFIGURE_DEPENDS so the build system picks up changes
# If you want to appease the CMake gods and avoid globs, manually add files like so:
# set(SourceFiles Source/PluginEditor.h Source/PluginProcessor.h Source/PluginEditor.cpp Source/PluginProcessor.cpp)
file(GLOB_RECURSE SourceFiles CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/source/*.h")
target_sources(SharedCode INTERFACE ${SourceFiles})

# The house interface lives in its own repository, github.com/Celine-audio/CelineUI,
# shared by every plugin. It includes this plugin's ProductInfo.h, theme fragments and
# ui/PluginLookAndFeel.h by name, so source/ goes on the path of everything SharedCode
# compiles.
#
# The submodule is what CI and a release build against. To work on the kit, point
# CELINE_UI_DIR at a checkout beside the plugins instead: one working copy built by
# every plugin, so a change is made once and tried everywhere.
target_include_directories(SharedCode INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/source")

set(CELINE_UI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/modules/CelineUI" CACHE PATH "The CelineUI checkout to build against")

if (NOT EXISTS "${CELINE_UI_DIR}/CelineUI.cmake")
    message(FATAL_ERROR "CelineUI not found at ${CELINE_UI_DIR}. "
                        "Run: git submodule update --init --recursive")
endif ()

include("${CELINE_UI_DIR}/CelineUI.cmake")
# LEAN, the look this plugin shares with the others drawn in it: its typography, controls,
# windows and update prompts, from CelineUI/Lean.
target_link_libraries(SharedCode INTERFACE CelineUI CelineUILean)

# Embeds assets/ as BinaryData. The only things in there are the format marks the
# About window shows; the interface itself is drawn in code and uses the system font.
include(Assets)

# MacOS only: Cleans up folder and target organization on Xcode.
include(XcodePrettify)

# This is where you can set preprocessor definitions for JUCE and your plugin
target_compile_definitions(SharedCode
    INTERFACE

    # JUCE_WEB_BROWSER and JUCE_USE_CURL off by default
    JUCE_WEB_BROWSER=0  # If you set this to 1, add `NEEDS_WEB_BROWSER TRUE` to the `juce_add_plugin` call

    # Curl only on Linux, where the update check's https needs it (NEEDS_CURL above,
    # and the link below so the Tests target gets it too).
    JUCE_USE_CURL=$<IF:$<PLATFORM_ID:Linux>,1,0>
    JUCE_VST3_CAN_REPLACE_VST2=0

    # Uncomment if you are paying for a an Indie/Pro license or releasing under GPLv3
    # JUCE_DISPLAY_SPLASH_SCREEN=0

    # lets the app known if we're Debug or Release
    CMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
    VERSION="${CURRENT_VERSION}"

    # JucePlugin_Name is for some reason doesn't use the nicer PRODUCT_NAME
    PRODUCT_NAME_WITHOUT_VERSION="AURA"
)

# Link to any other modules you added (with juce_add_module) here!
# Usually JUCE modules must have PRIVATE visibility
# See https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md#juce_add_module
# However, with Pamplejuce, you'll link modules to SharedCode with INTERFACE visibility
# This allows the JUCE plugin targets and the Tests target to link against it
target_link_libraries(SharedCode
    INTERFACE
    Assets
    juce_audio_utils
    juce_audio_processors
    juce_dsp
    juce_gui_basics
    juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(SharedCode INTERFACE juce::pkgconfig_JUCE_CURL_LINUX_DEPS)
endif ()

# Link the JUCE plugin targets our SharedCode target
target_link_libraries("${PROJECT_NAME}" PRIVATE SharedCode)

# IPP support, comment out to disable
include(PamplejuceIPP)

# Everything related to the tests target
include(Tests)

# The kit's own tests run in this suite, against this plugin's editor. They include
# helpers/test_helpers.h from here, so tests/ joins their path.
target_sources(Tests PRIVATE ${CELINE_UI_TESTS} ${CELINE_UI_LEAN_TESTS})
target_include_directories(Tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests")

# A separate target for Benchmarks (keeps the Tests target fast)
include(Benchmarks)

# The Benchmarks module globs only Catch2Main.cpp, where Tests.cmake globs every .cpp,
# so any other benchmark file has to be named here or it is silently not compiled. The
# module lives in the shared cmake submodule and is not ours to change; naming the
# sources is the part that belongs to this project anyway.
target_sources(Benchmarks PRIVATE benchmarks/Benchmarks.cpp)

# Output some config for CI (like our PRODUCT_NAME)
include(GitHubENV)
