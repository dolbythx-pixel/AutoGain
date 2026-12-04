cmake_minimum_required(VERSION 3.22)
project(AutoGain VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AutoGain
    PRODUCT_NAME "AutoGain"
    COMPANY_NAME "Benim"
    PLUGIN_MANUFACTURER_CODE Bnim
    PLUGIN_CODE Agn1
    FORMATS AU
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(AutoGain PRIVATE Main.cpp)
target_compile_definitions(AutoGain PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(AutoGain PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
