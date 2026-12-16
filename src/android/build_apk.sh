#!/bin/sh
# builds Deepwild.apk (run from the source folder)
set -e
SDK=${ANDROID_SDK:-/opt/android}; NDK=$SDK/ndk/26.3.11579264; BT=$SDK/build-tools/34.0.0; JAR=$SDK/platforms/android-34/android.jar
TC=$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin; GL=$NDK/sources/android/native_app_glue
W=/tmp/apkbuild; rm -rf $W; mkdir -p $W/lib/arm64-v8a $W/lib/armeabi-v7a
$TC/aarch64-linux-android26-clang -O2 -w -fPIC -shared -I. -I$GL android_main.c $GL/android_native_app_glue.c -o $W/lib/arm64-v8a/libdeepwild.so -landroid -llog -laaudio -lm -u ANativeActivity_onCreate -Wl,-s
$TC/armv7a-linux-androideabi26-clang -O2 -w -fPIC -shared -I. -I$GL android_main.c $GL/android_native_app_glue.c -o $W/lib/armeabi-v7a/libdeepwild.so -landroid -llog -laaudio -lm -u ANativeActivity_onCreate -Wl,-s
$BT/aapt2 compile --dir android/res -o $W/res.zip
$BT/aapt2 link -o $W/base.apk -I $JAR --manifest android/AndroidManifest.xml $W/res.zip --min-sdk-version 26 --target-sdk-version 34
(cd $W && zip -q -r base.apk lib)
$BT/zipalign -f -p 4 $W/base.apk $W/aligned.apk
[ -f android/deepwild.keystore ] || keytool -genkeypair -keystore android/deepwild.keystore -alias deepwild -keyalg RSA -keysize 2048 -validity 20000 -storepass deepwild -keypass deepwild -dname "CN=Deepwild" >/dev/null 2>&1
$BT/apksigner sign --ks android/deepwild.keystore --ks-pass pass:deepwild --key-pass pass:deepwild --out Deepwild.apk $W/aligned.apk
$BT/apksigner verify Deepwild.apk && ls -la Deepwild.apk
