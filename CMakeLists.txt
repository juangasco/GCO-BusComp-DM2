cmake_minimum_required(VERSION 3.22)

# En Windows: runtime estatico, asi el plugin no necesita instalar nada extra
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
# En Mac: binario universal (Apple Silicon + Intel)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")

project(BusComp VERSION 2.8.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_Declare(
    clap-juce-extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    # Version reciente (la 0.26.0 es anterior a JUCE 8 y falla en Mac)
    GIT_TAG 7adee3a1bd4684d4caa5601100e364abccff4b4d
)
FetchContent_MakeAvailable(JUCE clap-juce-extensions)

if(APPLE)
    set(BUSCOMP_FORMATS VST3 AU)
else()
    set(BUSCOMP_FORMATS VST3)
endif()

# AAX (Pro Tools): opcional. Solo se activa si se indica la ruta del SDK de AAX:
#   cmake -B build -DAAX_SDK_PATH=/ruta/al/aax-sdk ...
if(AAX_SDK_PATH)
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND BUSCOMP_FORMATS AAX)
elseif(BUSCOMP_AAX)
    # AAX con el SDK que ya trae JUCE (8 y 9): no hace falta bajar nada
    list(APPEND BUSCOMP_FORMATS AAX)
endif()

# El plugin clasico (BusComp) queda fuera del build. Para compilarlo tambien: cmake -B build -DBUILD_CLASSIC=ON
option(BUILD_CLASSIC "Compilar tambien el plugin clasico GCO BusComp" OFF)

if(BUILD_CLASSIC)
    juce_add_plugin(BusComp
        COMPANY_NAME "GCO Studios"
        BUNDLE_ID com.gcostudios.buscomp
        PLUGIN_MANUFACTURER_CODE Gcos
        PLUGIN_CODE Gbcp
        FORMATS ${BUSCOMP_FORMATS}
        PRODUCT_NAME "GCO BusComp"
        AAX_CATEGORY AAX_ePlugInCategory_Dynamics
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
    )

    target_sources(BusComp PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
    )

    target_include_directories(BusComp PRIVATE Source cmake_shim)

    target_compile_definitions(BusComp PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
    )

    target_link_libraries(BusComp
        PRIVATE
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endif()

# ---- Segundo plugin: GCO BusComp DM (dos compresores independientes, dual mono) ----
# RAMA DE PRUEBA 2.8 (2.8.1): usa otro codigo de plugin, bundle ID y CLAP ID que el release 1.0.0 para poder cargar los dos a la vez.
# En main (release) siguen: PLUGIN_CODE Gbcd, BUNDLE_ID com.gcostudios.buscompdm, CLAP_ID com.gcostudios.buscompdm, VERSION 1.0.0.
juce_add_plugin(BusCompDM
    COMPANY_NAME "GCO Studios"
    BUNDLE_ID com.gcostudios.buscompdm281
    PLUGIN_MANUFACTURER_CODE Gcos
    PLUGIN_CODE Gbd9
    FORMATS ${BUSCOMP_FORMATS}
    PRODUCT_NAME "GCO BusComp DM 2v81"
    AAX_CATEGORY AAX_ePlugInCategory_Dynamics
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(BusCompDM PRIVATE
    Source_DM/DMProcessor.cpp
    Source_DM/DMEditor.cpp
)

# Source_DM primero (sus archivos), Source solo para GyrafModel.h y LogoData.h compartidos
target_include_directories(BusCompDM PRIVATE Source_DM Source cmake_shim)

target_compile_definitions(BusCompDM PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(BusCompDM
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ---- Formato CLAP (extension gratuita de la comunidad) ----
# Genera un archivo .clap ademas del VST3. Los hosts que lo soportan (Reaper, Bitwig...) lo cargan igual.
if(BUILD_CLASSIC)
    clap_juce_extensions_plugin(TARGET BusComp
        CLAP_ID "com.gcostudios.buscomp"
        CLAP_FEATURES audio-effect compressor stereo)
endif()

clap_juce_extensions_plugin(TARGET BusCompDM
    CLAP_ID "com.gcostudios.buscompdm281"
    CLAP_FEATURES audio-effect compressor stereo)
