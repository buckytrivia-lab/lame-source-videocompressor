#!/bin/sh
# Builds libmp3lame.so (official LAME 4.1, unmodified, without its MP3 decoder) and the app's
# small bridge liblamejni.so for Android.
#
#   sh build-lame.sh NDK_FOLDER OUTPUT_FOLDER
#
# NDK_FOLDER     an unpacked Android NDK r28 or newer. The app uses r30 (30.0.16248370).
# OUTPUT_FOLDER  gets one folder per processor type. In the app this is app/src/main/jniLibs.
#
# lame-4.1.tar.gz is used from this script's folder, or downloaded when it isn't there.
# To use a changed LAME in the app: change the source, build it the same way, replace
# lib/<processor>/libmp3lame.so in the APK, then sign the APK with your own key and install it.
set -eu
[ $# = 2 ] || { sed -n '2,15p' "$0"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
ndk=$(cd "$1" && pwd)
mkdir -p "$2"; out=$(cd "$2" && pwd)
name=lame-4.1
sha=9e429838b6f7d222c1c8b13aba22adf51a3dbb5e85ef835a1a9dc3d17967bb11
api=29
bin=$(echo "$ndk"/toolchains/llvm/prebuilt/*/bin)
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT

tar="$here/$name.tar.gz"
[ -f "$tar" ] || { tar="$work/$name.tar.gz"
    curl -fL -o "$tar" "https://downloads.sourceforge.net/project/lame/lame/4.1/$name.tar.gz"; }
if command -v sha256sum >/dev/null; then have=$(sha256sum "$tar"); else have=$(shasum -a 256 "$tar"); fi
[ "${have%% *}" = "$sha" ] || { echo "$name.tar.gz is not the official file"; exit 1; }

build() { # processor type, compiler target, configure host
    dir="$work/$1"; mkdir -p "$dir" "$out/$1"
    tar xzf "$tar" -C "$dir"
    cc="$bin/$2$api-clang"
    # 16 KB pages, as Google Play requires. Paths are left out so that builds can be compared.
    link="-Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384 -Wl,--build-id=none"
    c="-O3 -ffile-prefix-map=$dir=."
    ( cd "$dir/$name"
      CC="$cc" AR="$bin/llvm-ar" RANLIB="$bin/llvm-ranlib" STRIP="$bin/llvm-strip" NM="$bin/llvm-nm" \
      CFLAGS="$c" LDFLAGS="$link" ./configure --host="$3" --enable-shared --disable-static \
          --disable-frontend --disable-decoder --disable-analyzer-hooks --disable-dependency-tracking
      make -j4 ) > "$dir/log" 2>&1 || { tail -30 "$dir/log"; exit 1; }
    cp "$dir/$name/libmp3lame/.libs/libmp3lame.so" "$out/$1/"
    "$cc" $c -Wall -shared -fPIC -fvisibility=hidden $link -Wl,-z,defs -Wl,-soname,liblamejni.so \
        -I"$dir/$name/include" "$here/lame_jni.c" -L"$out/$1" -lmp3lame -o "$out/$1/liblamejni.so"
    "$bin/llvm-strip" --strip-unneeded "$out/$1/libmp3lame.so" "$out/$1/liblamejni.so"
    echo "built $1"
}
build arm64-v8a aarch64-linux-android aarch64-linux-android & s=$!
build armeabi-v7a armv7a-linux-androideabi arm-linux-androideabi & p=$!
build x86_64 x86_64-linux-android x86_64-linux-android & q=$!
build x86 i686-linux-android i686-linux-android & r=$!
for j in $s $p $q $r; do wait "$j"; done
ls -l "$out"/*/*.so
