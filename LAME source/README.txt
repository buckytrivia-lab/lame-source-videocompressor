LAME in Video Compressor Converter 4K
=====================================

The Android app "Video Compressor Converter 4K" uses LAME 4.1 to create MP3 files.
LAME is Copyright (c) 1999-2026 The LAME project and its contributors. It is covered by the
GNU Library General Public License, version 2 or any later version (see COPYING.txt).
Website: https://lame.sourceforge.io/

What is here
  lame-4.1.tar.gz   The official release, unmodified. This is the complete source of libmp3lame.so.
                    SHA-256 9e429838b6f7d222c1c8b13aba22adf51a3dbb5e85ef835a1a9dc3d17967bb11
                    From https://sourceforge.net/projects/lame/files/lame/4.1/
  build-lame.sh     The script that built libmp3lame.so for the app, with every setting used.
                    LAME's MP3 decoder is turned off (--disable-decoder).
  lame_jni.c        The app's own bridge between its Kotlin code and LAME. It becomes the
                    separate file liblamejni.so.
  COPYING.txt       The license of LAME.

Build it
  Install the Android NDK r30 (30.0.16248370), then run:
    sh build-lame.sh /path/to/android-ndk-r30 output

Use your own version of LAME in the app
  1. Unpack lame-4.1.tar.gz, change it and build it with the same settings.
  2. Replace lib/<processor type>/libmp3lame.so in the app's APK.
  3. Align and sign the APK with your own key (zipalign -P 16 4, apksigner) and install it.
     Android asks you to uninstall the original app first, because the key is different.
  You may change the app for your own use and reverse engineer it to debug such changes.
