### [INTRODUCTION](https://github.com/sz3/cimbar) | [ABOUT](https://github.com/sz3/cimbar/blob/master/ABOUT.md) | CFC | [LIBCIMBAR](https://github.com/sz3/libcimbar)

## CameraFileCopy

This is an android app for receiving data over the camera as a one-way data channel. It does not use any antennas (wifi, bluetooth, nfc, ...) or other tricks. Notably, this means it works just as well in airplane mode.

The app reads animated [cimbar codes](https://github.com/sz3/libcimbar). Nearly all the interesting logic is from libcimbar -- included via a git subtree.

The *sender* component of cfc is a cimbar encoder -- such as https://cimbar.org. Navigate to that website (or use libcimbar's `cimbar_send` to generate barcodes natively), open a file to initialize the cimbar stream, and point the app+camera at the animated barcode.

## Release apks

[<img src="https://fdroid.gitlab.io/artwork/badge/get-it-on.png"
     alt="Get it on F-Droid"
     height="80">](https://f-droid.org/packages/org.cimbar.camerafilecopy/)
[<img src="https://play.google.com/intl/en_us/badges/images/generic/en-play-badge.png"
     alt="Get it on Google Play"
     height="80">](https://play.google.com/store/apps/details?id=org.cimbar.camerafilecopy)

Release apks are also available here: https://github.com/sz3/cfc/releases/

Only arm64-v8a is officially supported at the moment, because that is all I can test for.

## Building

1. Install Android Studio and JDK 17. The Gradle wrapper uses Gradle 8.2 and Android Gradle Plugin 8.2.2.
2. Install Android SDK platform 34, build tools 35.0.1, NDK 29.0.14206865, and CMake 3.16.3 or newer as requested by `app/build.gradle`. The app currently targets API 36; the plugin may warn about its compile SDK. Only `arm64-v8a` is configured.
3. Initialize the assets submodule: `git submodule update --init --recursive`. The build verifies the bundled WebAssembly file's SHA-256.
4. Download the [OpenCV Android SDK](https://github.com/opencv/opencv/releases). The project's previous local configuration used 4.12; a clean build with that version has not been verified here. Extract it and set `OPENCV_ANDROID_SDK` to the directory containing `sdk/`, or pass `-Popencvsdk=/path/to/OpenCV-android-sdk` to Gradle.
5. Open the repository in Android Studio or run `./gradlew :app:assembleDebug`. Select a JDK 17 installation using Android Studio or `JAVA_HOME`; no machine-specific JDK path is required in the repository.

The host-side native regression tests and their commands are documented in `app/src/cpp/concurrent/test/README.md`. They do not replace a build and camera/save tests on Android.

I found this project incredibly useful for getting started:

https://github.com/VlSomers/native-opencv-android-template

## licensing, dependencies, etc

The code in cfc, such as it is, is MIT licensed. It is mostly a blend of various tutorial apps + wrapper code around libcimbar.

The libcimbar code is MPL 2.0. libcimbar's dependencies are a variety of MIT, BSD, zlib, boost, apache, ...

