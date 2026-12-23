#!/usr/bin/env bash
# Build from a trusted, natively linked x86_64 release executable.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/.."
exe=$(realpath "${1:-build/Sprixion}")
[[ -x "$exe" && $(uname -m) == x86_64 ]] || { echo 'Expected a Linux x86_64 build.' >&2; exit 1; }
: "${APPIMAGETOOL:=appimagetool}"
: "${APPIMAGE_RUNTIME:?Set APPIMAGE_RUNTIME to the type2-runtime x86_64 file}"
plugins=$("${QMAKE:-qmake6}" -query QT_INSTALL_PLUGINS)
version=$(awk '/^project\(Sprixion VERSION /{print $3}' CMakeLists.txt)
mkdir -p dist
work=$(mktemp -d dist/.appimage-XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
app="$work/AppDir"
mkdir -p "$app"/usr/{bin,lib,plugins,share/licenses}
cp "$exe" "$app/usr/bin/Sprixion"
cp LICENSE "$app/usr/share/licenses/Sprixion.txt"
cp packaging/sprixion.{desktop,svg} "$app/"
rsvg-convert -w 256 -h 256 -o "$app/sprixion.png" packaging/sprixion.svg
cat > "$app/AppRun" <<'RUN'
#!/bin/sh
root="$(dirname "$(readlink -f "$0")")/usr"
export LD_LIBRARY_PATH="$root/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$root/plugins"
unset QT_QPA_PLATFORM_PLUGIN_PATH
exec "$root/bin/Sprixion" "$@"
RUN
chmod +x "$app/AppRun"
printf '[Paths]\nPrefix=..\nPlugins=plugins\n' > "$app/usr/bin/qt.conf"

# X11, native Wayland, and the headless platform used by the package smoke test.
shopt -s nullglob
for plugin in "$plugins"/platforms/libq{xcb,offscreen}.so "$plugins"/platforms/libqwayland*.so \
              "$plugins"/wayland-{decoration-client,shell-integration,graphics-integration-client}/*.so \
              "$plugins"/xcbglintegrations/*.so "$plugins"/imageformats/libqsvg.so; do
    install -Dm755 "$plugin" "$app/usr/plugins/${plugin#"$plugins/"}"
done
# ldd resolves the recursive closure. Keep the host loader, glibc and video drivers.
ldd "$exe" "$app"/usr/plugins/*/*.so > "$work/ldd"
if grep '=> not found' "$work/ldd"; then exit 1; fi
while read -r soname source; do
    case "$soname" in
        libfontconfig.so.*) continue ;; # Match the host's font configuration syntax.
        /*|libc.so.*|libm.so.*|libdl.so.*|libpthread.so.*|librt.so.*|libresolv.so.*|libutil.so.*|libGL*|libOpenGL*|libEGL*|libdrm*|libgbm*|libvulkan*) continue ;;
    esac
    cp -L "$source" "$app/usr/lib/$soname"
    printf '%s\n' "$(realpath "$source")" >> "$work/sources"
done < <(awk '$2=="=>" && $3~/^\// {print $1,$3}' "$work/ldd" | sort -u)
if command -v pacman >/dev/null; then
    xargs pacman -Qqo < "$work/sources" | sort -u > "$work/packages"
    while read -r pkg; do
        if [[ -d /usr/share/licenses/$pkg ]]; then
            cp -rL "/usr/share/licenses/$pkg" "$app/usr/share/licenses/"
        fi
    done < "$work/packages"
elif command -v dpkg-query >/dev/null; then
    (xargs dpkg-query -S < "$work/sources" || true) | cut -d: -f1 | sort -u > "$work/packages"
    while read -r pkg; do
        if [[ -f /usr/share/doc/$pkg/copyright ]]; then
            cp "/usr/share/doc/$pkg/copyright" "$app/usr/share/licenses/$pkg.txt"
        fi
    done < "$work/packages"
fi
ARCH=x86_64 "$APPIMAGETOOL" --no-appstream --runtime-file "$APPIMAGE_RUNTIME" "$app" "$work/Sprixion.AppImage"
mv "$work/Sprixion.AppImage" "dist/Sprixion-$version-x86_64.AppImage"
