cmake_minimum_required(VERSION 3.16)

project(first_qt_quick_app VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Quick
    QuickControls2
    Multimedia
    MultimediaQuickPrivate
    Concurrent
)

add_compile_definitions(QT_CONTEXT)

# add vulkan 3dgs module support
add_subdirectory(3dgs_cpp)
# enable QtQuick interface
add_compile_definitions(VKGS_ENABLE_QTQUICK)

# load OpenCV
# I build it from source code, including android & windows desktop platform
# IMPORTANT NOTE: You must use the same build tools with QT for avoiding imcompatible ABI.
# for example, to build on android, you need to use the `CMAKE_TOOLCHAIN_FILE` providing by android NDK:
    # cmake \
    #   -S . \
    #   -B ./build/android/arm64-v8a \
    #   -G "Ninja" \
    #   -D CMAKE_TOOLCHAIN_FILE=/path/to/android-ndk/build/cmake/android.toolchain.cmake \
    #   -D ANDROID_ABI=arm64-v8a \
    #   -D ANDROID_PLATFORM=android-21 \
    #   -D BUILD_SHARED_LIBS=OFF \
    #   -D BUILD_TESTS=OFF \
    #   -D BUILD_PERF_TESTS=OFF \
    #   -D BUILD_ANDROID_PROJECTS=OFF \
    #   -D BUILD_opencv_java=OFF \
    #   -D BUILD_opencv_python=OFF \
    #   -D CMAKE_BUILD_TYPE=Release \
# if you build on desktop(MinGW64), lt looks like:
    # cmake \
    #   -S . \
    #   -B ./build/desktop/mingw64 \
    #   -G "MinGW Makefiles" \
    #   -D CMAKE_MAKE_PROGRAM=/path_to_Qt/Tools/mingw1310_64/bin/mingw32-make.exe \
    #   -D CMAKE_C_COMPILER=/path_to_Qt/Tools/mingw1310_64/bin/gcc.exe \
    #   -D CMAKE_CXX_COMPILER=/path_to_Qt/Tools/mingw1310_64/bin/g++.exe \
    #   -D CMAKE_C_STANDARD=11 \
    #   -D BUILD_SHARED_LIBS=OFF \
    #   -D BUILD_TESTS=OFF \
    #   -D CMAKE_BUILD_TYPE=Release \
# You can adjust it according to actual situation
string(REPLACE "\\" "/" PATH_OpenCV $ENV{PATH_OPENCV}) # $ENV{PATH_OPENCV} -> ${PATH_OpenCV}
if(ANDROID)
    set(OpenCV_DIR "${PATH_OpenCV}/build/android/${ANDROID_ABI}")
    set(OpenCV_LIB_PATH ${OpenCV_DIR}/lib/${ANDROID_ABI})
    set(REQUIRED_OPENCV_LIBS "${OpenCV_LIB_PATH}/libopencv_calib3d.a")
else(WIN32)
    set(DESKTOP_GENERATOR "mingw64")
    set(OpenCV_DIR "${PATH_OpenCV}/build/desktop/${DESKTOP_GENERATOR}")
    set(OpenCV_LIB_PATH ${OpenCV_DIR}/lib)
    # include_directories(${PATH_OpenCV}/include)
    set(REQUIRED_OPENCV_LIBS "${OpenCV_LIB_PATH}/libopencv_calib3d4120.a")
endif()

message(STATUS "OpenCV_DIR: ${OpenCV_DIR}")
find_package(OpenCV REQUIRED)

qt_standard_project_setup(REQUIRES 6.8)

# enable qrc index resources
set(CMAKE_AUTORCC ON)

qt_add_executable(appfirst_qt_quick_app
    main.cpp
    media_processor.cpp
    res.qrc
    vulkan_item.cpp
)

message(STATUS "OpenCV_LIB_PATH: ${OpenCV_LIB_PATH}")

target_link_libraries(appfirst_qt_quick_app
    PRIVATE
    ${REQUIRED_OPENCV_LIBS}
    3dgs_cpp
)

qt_add_qml_module(appfirst_qt_quick_app
    URI first_qt_quick_app
    VERSION 1.0
    QML_FILES
        Main.qml
        SOURCES media_processor.hpp
        SOURCES media_processor.cpp
        SOURCES image_provider.hpp
        RESOURCES res.qrc
        RESOURCES android/AndroidManifest.xml android/build.gradle android/res/values/libs.xml android/res/xml/qtprovider_paths.xml android/gradle/wrapper/gradle-wrapper.jar android/gradle/wrapper/gradle-wrapper.properties android/gradle.properties android/gradlew android/gradlew.bat
        SOURCES vulkan_item.hpp
        SOURCES vulkan_item.cpp
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appfirst_qt_quick_app PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appfirst_qt_quick_app
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/android"
)

target_link_libraries(appfirst_qt_quick_app
    PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Multimedia
    Qt6::MultimediaQuickPrivate
    Qt6::Concurrent
    ${OpenCV_LIBS}
)

include(GNUInstallDirs)
install(TARGETS appfirst_qt_quick_app
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
