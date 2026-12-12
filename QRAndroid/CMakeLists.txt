cmake_minimum_required(VERSION 3.21)
project(VoiceQRReader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets TextToSpeech CorePrivate)
qt_standard_project_setup()

qt_add_executable(VoiceQRReader
    main.cpp
    mainwindow.cpp
    fileprocessor.cpp
    mainwindow.h
    fileprocessor.h
)

target_link_libraries(VoiceQRReader PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::TextToSpeech
    Qt6::CorePrivate
)

# Android настройки
if(ANDROID)
    set_target_properties(VoiceQRReader PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 31
        QT_ANDROID_ABIS "arm64-v8a"
    )
endif()