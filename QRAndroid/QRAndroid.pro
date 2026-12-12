QT += core gui widgets texttospeech core-private

CONFIG += c++11
   TARGET = VoiceQRReader
   TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    fileprocessor.cpp \

HEADERS += \
    mainwindow.h \
    fileprocessor.h \

# Android-настройки
android {
    ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android
    ANDROID_ABIS = arm64-v8a
    ANDROID_MIN_SDK_VERSION = 28
    ANDROID_TARGET_SDK_VERSION = 31
}