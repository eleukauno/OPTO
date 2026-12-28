cmake_minimum_required(VERSION 3.22)

project(ZEROFIVE VERSION 1.18.1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo")

# JUCE se descarga solo (para usar una copia local: -DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(ZF_FORMATS VST3)
if(APPLE)
    list(APPEND ZF_FORMATS AU)
endif()

option(ZF_BUILD_TESTS "Compilar el test interno" OFF)

# Tipografias de la marca (licencia SIL Open Font License, ver Common/fonts/OFL.txt)
juce_add_binary_data(ZFFonts SOURCES
    Common/fonts/BarlowCondensed-SemiBold.ttf
    Common/fonts/BarlowCondensed-Medium.ttf
    Common/fonts/ShareTechMono-Regular.ttf
    Common/fonts/CrimsonText-SemiBold.ttf
    Common/fonts/CrimsonText-Regular.ttf)
set_target_properties(ZFFonts PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
set(ZF_ALL_SOURCES "")

# zf_add_plugin(<target> <carpeta> "<nombre visible>" <codigo 4 letras> <categoria vst3> <clase>)
function(zf_add_plugin target folder product code category)
    juce_add_plugin(${target}
        PRODUCT_NAME "${product}"
        COMPANY_NAME "zerofive"
        COMPANY_WEBSITE "https://github.com/eleukauno"
        BUNDLE_ID "com.zerofive.${target}"
        PLUGIN_MANUFACTURER_CODE Zrfv
        PLUGIN_CODE ${code}
        FORMATS ${ZF_FORMATS}
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Fx ${category}
        AU_MAIN_TYPE kAudioUnitType_Effect)

    target_sources(${target} PRIVATE ${folder}/Processor.cpp)
    target_include_directories(${target} PRIVATE Common)
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(${target}
        PRIVATE
            ZFFonts
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endfunction()

zf_add_plugin(FastVocalControl  Plugins/FastVocalControl  "ZF - FASTVOCALCONTROL"  Fvc1 Dynamics)
zf_add_plugin(RealVocalComp     Plugins/RealVocalComp     "ZF - REALVOCALCOMP"     Rvc1 Dynamics)
zf_add_plugin(CleanVocalEq      Plugins/CleanVocalEq      "ZF - CLEANVOCALEQ LEGACY" Cve1 EQ)
zf_add_plugin(SouthsideComp     Plugins/SouthsideComp     "ZF - SOUTHSIDECOMP"     Ssc1 Dynamics)
zf_add_plugin(HustlersDistorsion Plugins/HustlersDistorsion "ZF - HUSTLERSDISTORSION" Hds1 Distortion)
zf_add_plugin(HustleQualizer    Plugins/HustleQualizer    "ZF - HUSTLEQUALIZER LEGACY" Hqz1 EQ)
zf_add_plugin(Satunique         Plugins/Satunique         "ZF - SATUNIQUE"         Stq1 Distortion)
zf_add_plugin(MultipleModule    Plugins/MultipleModule    "ZF - MULTIPLEMODULE"    Mmd1 Dynamics)
zf_add_plugin(JadeChoir         Plugins/JadeChoir         "ZF - JADECHOIR"         Jch1 Modulation)
zf_add_plugin(Nebula            Plugins/Nebula            "ZF - NEBULA"            Nbl1 Distortion)
zf_add_plugin(DustMachine       Plugins/DustMachine       "ZF - DUSTMACHINE"       Dsm1 Distortion)
zf_add_plugin(HustleGraphic     Plugins/HustleGraphic     "ZF - HUSTLEQUALIZER"    Hqz2 EQ)
zf_add_plugin(Turntablist       Plugins/Turntablist       "ZF - TURNTABLIST"       Ttb1 "Pitch Shift")

# instrumentos (reciben MIDI; CHORDMACHINE ademas manda MIDI)
function(zf_add_synth target folder product code midiOut)
    juce_add_plugin(${target}
        PRODUCT_NAME "${product}"
        COMPANY_NAME "zerofive"
        COMPANY_WEBSITE "https://github.com/eleukauno"
        BUNDLE_ID "com.zerofive.${target}"
        PLUGIN_MANUFACTURER_CODE Zrfv
        PLUGIN_CODE ${code}
        FORMATS ${ZF_FORMATS}
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT ${midiOut}
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Synth
        AU_MAIN_TYPE kAudioUnitType_MusicDevice)
    target_sources(${target} PRIVATE ${folder}/Processor.cpp)
    target_include_directories(${target} PRIVATE Common)
    target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_MP3AUDIOFORMAT=1)
    target_link_libraries(${target}
        PRIVATE ZFFonts juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endfunction()

zf_add_plugin(VocalEq2          Plugins/VocalEq2          "ZF - CLEANVOCALEQ"      Cve2 EQ)
zf_add_plugin(ReverseVerb       Plugins/ReverseVerb       "ZF - REVERSEVERB"       Rvv1 Reverb)
zf_add_plugin(SnareBuild        Plugins/SnareBuild        "ZF - SNAREBUILD"        Snb1 Dynamics)
zf_add_plugin(FilterSweep       Plugins/FilterSweep       "ZF - FILTERSWEEP"       Fsw1 Filter)
zf_add_plugin(DarkVerb          Plugins/DarkVerb          "ZF - DARKVERB"          Dkv1 Reverb)
zf_add_plugin(DustKeys          Plugins/DustKeys          "ZF - DUSTKEYS"          Dky1 Analyzer)
zf_add_plugin(DrumlessBox       Plugins/DrumlessBox       "ZF - DRUMLESSBOX"       Dlb1 Dynamics)
zf_add_plugin(ChopShop          Plugins/ChopShop          "ZFIVECHOPPER"           Chs1 Delay)
zf_add_plugin(CrateDigger       Plugins/CrateDigger       "ZF - CRATEDIGGER"       Cdg1 Distortion)
zf_add_synth(VintageKeys        Plugins/VintageKeys       "ZF - VINTAGEKEYS"       Vks1 FALSE)
zf_add_synth(DustPad            Plugins/DustPad           "ZF - DUSTPAD"           Dpd1 FALSE)
zf_add_synth(ReeseBass          Plugins/ReeseBass         "ZF - REESEBASS"         Rsb1 FALSE)
zf_add_synth(HatRoller          Plugins/HatRoller         "ZF - HATROLLER"         Hrl2 FALSE)
zf_add_synth(ChordMachine       Plugins/ChordMachine      "ZF - CHORDMACHINE"      Chm1 TRUE)

# ---------------------------------------------------------------- linea HUSTLE (interfaces grandes con teclado)
# zf_add_hustle(<target> <carpeta> "<nombre>" <codigo> <tipo: synth|fx> <midiOut TRUE/FALSE> <standalone TRUE/FALSE>)
function(zf_add_hustle target folder product code kind midiOut standalone)
    set(fmts ${ZF_FORMATS})
    if(standalone)
        list(APPEND fmts Standalone)
    endif()
    if(kind STREQUAL "synth")
        set(isSynth TRUE)
        set(cats Instrument Synth)
        set(auType kAudioUnitType_MusicDevice)
    else()
        set(isSynth FALSE)
        set(cats Fx Analyzer)
        set(auType kAudioUnitType_Effect)
    endif()
    juce_add_plugin(${target}
        PRODUCT_NAME "${product}"
        COMPANY_NAME "zerofive"
        COMPANY_WEBSITE "https://github.com/eleukauno"
        BUNDLE_ID "com.zerofive.${target}"
        PLUGIN_MANUFACTURER_CODE Zrfv
        PLUGIN_CODE ${code}
        FORMATS ${fmts}
        IS_SYNTH ${isSynth}
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT ${midiOut}
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "HUSTLE AUDIO TO MIDI usa el microfono para transcribir"
        COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES ${cats}
        AU_MAIN_TYPE ${auType})
    target_sources(${target} PRIVATE ${folder}/Processor.cpp)
    target_include_directories(${target} PRIVATE Common)
    target_compile_definitions(${target} PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_MP3AUDIOFORMAT=1)
    target_link_libraries(${target}
        PRIVATE ZFFonts juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endfunction()

zf_add_hustle(HustleHarmonizer  Plugins/HustleHarmonizer  "HUSTLE HARMONIZER"      Hhz1 synth TRUE FALSE)
zf_add_hustle(HustleAudioToMidi Plugins/HustleAudioToMidi "HUSTLE AUDIO TO MIDI"   Ha2m fx FALSE TRUE)
zf_add_hustle(HustleAbyss       Plugins/HustleAbyss       "HUSTLE ABYSS"           Haby synth FALSE FALSE)
zf_add_hustle(LoudMeter         Plugins/LoudMeter         "ZF - LOUDMETER"         Ldm1 fx FALSE FALSE)
zf_add_hustle(VocalEngine       Plugins/VocalEngine       "ZF- VOCAL ENGINE"       Vce1 fx FALSE FALSE)
zf_add_hustle(TapeStop          Plugins/TapeStop          "ZF - TAPE STOP"         Tst1 fx FALSE FALSE)
zf_add_hustle(Velvet            Plugins/Velvet            "ZF - VELVET"            Vlv1 synth FALSE FALSE)
zf_add_hustle(VoxEngine         Plugins/VoxEngine         "ZF - VOX ENGINE"        Vxen fx FALSE FALSE)
zf_add_hustle(VoxMod            Plugins/VoxMod            "ZF - VOXMOD"            Vxmd fx FALSE FALSE)
zf_add_hustle(SoulTheory        Plugins/SoulTheory        "SOUL THEORY"            Stfx fx TRUE FALSE)
zf_add_hustle(ScreenRec         Plugins/ScreenRec         "ZF SCREEN RECORDER"     Zfsr fx FALSE FALSE)
target_sources(ScreenRec PRIVATE Plugins/ScreenRec/Win32.cpp)
juce_add_binary_data(WoodBassData NAMESPACE WoodBassData HEADER_NAME WoodBassData.h SOURCES
    Plugins/WoodBass/woodbass.pack
    Plugins/WoodBass/img/wb_bass.jpg
    Plugins/WoodBass/img/wb_scroll.jpg
    Plugins/WoodBass/img/wb_mic.jpg
    Plugins/WoodBass/img/wb_header.jpg)
set_target_properties(WoodBassData PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
zf_add_hustle(WoodBass          Plugins/WoodBass          "ZF - WOODBASS"          Wdbs synth FALSE FALSE)
target_link_libraries(WoodBass PRIVATE WoodBassData)
zf_add_hustle(DrumVault         Plugins/DrumVault         "ZF - DRUMVAULT"         Dvlt synth FALSE FALSE)

# Test interno: procesa senales con cada preset de cada plugin y renderiza capturas de la interfaz
if(ZF_BUILD_TESTS)
    juce_add_console_app(ZFTest PRODUCT_NAME "ZFTest")
    target_sources(ZFTest PRIVATE tests/zf_test.cpp)
    target_include_directories(ZFTest PRIVATE Common)
    target_compile_definitions(ZFTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="ZFTest" JucePlugin_VersionString="1.0.0" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(ZFTest PRIVATE ZFFonts juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics)

    juce_add_console_app(HustleTest PRODUCT_NAME "HustleTest")
    target_sources(HustleTest PRIVATE tests/hustle_test.cpp)
    target_include_directories(HustleTest PRIVATE Common)
    target_compile_definitions(HustleTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="HustleTest" JucePlugin_VersionString="1.0.0" JUCE_MODAL_LOOPS_PERMITTED=1 HUSTLE_A2M=1 HUSTLE_ABYSS=1 HUSTLE_LOUD=1)
    target_link_libraries(HustleTest PRIVATE ZFFonts juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics)
    juce_add_console_app(VETest PRODUCT_NAME "VETest")
    target_sources(VETest PRIVATE tests/ve_test.cpp)
    target_include_directories(VETest PRIVATE Common)
    target_compile_definitions(VETest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="VETest" JucePlugin_VersionString="1.0.0" JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_MP3AUDIOFORMAT=1)
    target_link_libraries(VETest PRIVATE ZFFonts juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics)
    foreach(t TSTest VVTest DVTest FXTest)
        string(TOLOWER ${t} tl)
        string(REPLACE "test" "_test" tf ${tl})
        if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/${tf}.cpp)
            juce_add_console_app(${t} PRODUCT_NAME "${t}")
            target_sources(${t} PRIVATE tests/${tf}.cpp)
            target_include_directories(${t} PRIVATE Common)
            target_compile_definitions(${t} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
                JucePlugin_Name="${t}" JucePlugin_VersionString="1.0.0" JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_MP3AUDIOFORMAT=1)
            target_link_libraries(${t} PRIVATE ZFFonts juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics)
            if(${t} STREQUAL "FXTest" AND DEFINED FX_DEFS)
                target_compile_definitions(${t} PRIVATE ${FX_DEFS})
            endif()
            if(${t} STREQUAL "FXTest")
                target_link_libraries(${t} PRIVATE WoodBassData)
            endif()
        endif()
    endforeach()
endif()
