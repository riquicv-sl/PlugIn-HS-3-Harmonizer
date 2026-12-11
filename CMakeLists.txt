cmake_minimum_required(VERSION 3.25)
project(HS3 VERSION 1.1.0)

# Rutas a JUCE y clap-juce-extensions (cambiar si están en otra carpeta)
set(JUCE_DIR "C:/Dev/JUCE" CACHE PATH "Carpeta de JUCE")
set(CLAP_JUCE_DIR "C:/Dev/clap-juce-extensions" CACHE PATH "Carpeta de clap-juce-extensions")

add_subdirectory(${JUCE_DIR} JUCE)
add_subdirectory(${CLAP_JUCE_DIR} clap_juce_extensions EXCLUDE_FROM_ALL)

juce_add_plugin(HS3
    COMPANY_NAME "RCV Audio"
    PLUGIN_MANUFACTURER_CODE Rcva
    PLUGIN_CODE Hs3h
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    FORMATS VST3 Standalone
    PRODUCT_NAME "HS-3 Harmonizer"
    BUNDLE_ID com.rcvaudio.hs3
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Imágenes de la interfaz, incrustadas dentro del plugin
juce_add_binary_data(HS3Recursos SOURCES
    Recursos/fondo_2x.png
    Recursos/perilla_2x.png
    Recursos/perilla_chica_2x.png
    Recursos/selector_2x.png
    Recursos/toggle_2x.png
    Recursos/lampara_2x.png
    Recursos/led_clip_2x.png
    Recursos/vu_aguja_2x.png)

target_sources(HS3 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(HS3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(HS3
    PRIVATE HS3Recursos juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

clap_juce_extensions_plugin(TARGET HS3
    CLAP_ID "com.rcvaudio.hs3"
    CLAP_FEATURES audio-effect pitch-shifter stereo)
