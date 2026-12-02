#!/usr/bin/env bash
# Builds an installable Debian package for CuteGit. It uses the same install
# rules as scripts/build.sh, but stages into a temporary root instead of /usr.
set -Eeuo pipefail
umask 022

cd "$(dirname "$0")/.."
root_dir="$(pwd)"
version="$(sed -n 's/^project(cutegit VERSION \([0-9][0-9.]*\).*/\1/p' CMakeLists.txt)"
revision="${DEB_REVISION:-1}"
arch="$(dpkg --print-architecture)"
package="cutegit"
versioned="${version}-${revision}"
build_dir="$root_dir/build-deb"
stage="$(mktemp -d)"
chmod 755 "$stage"
trap 'rm -rf "$stage"' EXIT

[[ -n "$version" ]] || { echo "Could not read the project version." >&2; exit 1; }
for tool in dpkg-deb dpkg-shlibdeps gzip; do
    command -v "$tool" >/dev/null 2>&1 || {
        echo "$tool is required; install dpkg-dev and dpkg." >&2
        exit 1
    }
done

cmake -S "$root_dir" -B "$build_dir" \
    -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build "$build_dir" --parallel "$(nproc)"

rm -rf "$stage/usr"
DESTDIR="$stage" cmake --install "$build_dir" --prefix /usr
if command -v strip >/dev/null 2>&1; then
    strip --strip-unneeded "$stage/usr/bin/cutegit"
fi

install -d "$stage/usr/share/doc/$package"
cp LICENSE "$stage/usr/share/doc/$package/copyright"
cp README.md SECURITY.md "$stage/usr/share/doc/$package/"
cat > "$stage/usr/share/doc/$package/changelog.Debian" <<CHANGELOG
$package ($versioned) unstable; urgency=medium

  * Initial release.

 -- Amadeo Nesi <amadeonesi@gmail.com>  $(date -R)
CHANGELOG
gzip -9 -n "$stage/usr/share/doc/$package/changelog.Debian"
install -d "$stage/usr/share/man/man1"
cp packaging/cutegit.1 "$stage/usr/share/man/man1/cutegit.1"
gzip -9 -n "$stage/usr/share/man/man1/cutegit.1"

# Keep directory and file modes conventional regardless of the source tree.
find "$stage/usr" -type d -exec chmod 755 {} +
find "$stage/usr/share" -type f -exec chmod 644 {} +
chmod 755 "$stage/usr/bin/cutegit"

install -d "$stage/DEBIAN"
cp packaging/postinst packaging/postrm "$stage/DEBIAN/"
chmod 755 "$stage/DEBIAN/postinst" "$stage/DEBIAN/postrm"

# Let dpkg work out the shlibs list from the built executable.
shlibs_dir="$(mktemp -d)"
trap 'rm -rf "$stage" "$shlibs_dir"' EXIT
install -d "$shlibs_dir/debian"
cat > "$shlibs_dir/debian/control" <<CONTROL
Source: $package
Section: vcs
Priority: optional
Maintainer: Amadeo Nesi <amadeonesi@gmail.com>
Build-Depends: debhelper-compat (= 13)
Standards-Version: 4.7.0

Package: $package
Architecture: any
Description: native Git client for Cutefish
 CuteGit is a Git client for the Cutefish desktop.
CONTROL
shlibs="$(cd "$shlibs_dir" && dpkg-shlibdeps -O "$stage/usr/bin/cutegit" 2>"$shlibs_dir/error" | sed -n 's/^shlibs:Depends=//p')"
if [[ -z "$shlibs" ]]; then
    cat "$shlibs_dir/error" >&2
    echo "Could not determine the package dependencies." >&2
    exit 1
fi

installed_size="$(du -sk "$stage/usr" | cut -f1)"
cat > "$stage/DEBIAN/control" <<CONTROL
Package: $package
Version: $versioned
Architecture: $arch
Maintainer: Amadeo Nesi <amadeonesi@gmail.com>
Installed-Size: $installed_size
Depends: $shlibs, git, curl
Section: vcs
Priority: optional
Homepage: https://github.com/amadeonesi/cutegit
Description: native Git client for Cutefish
 CuteGit is a native Git client for the Cutefish desktop, built with
 cutefish-toolkit. It supports local repositories, staging, diffs, commits,
 history, branches and synchronisation through Git. GitHub account setup uses
 a personal access token for repository listing, cloning and HTTPS
 authentication.
CONTROL

install -d "$root_dir/dist"
deb="$root_dir/dist/${package}_${versioned}_${arch}.deb"
rm -f "$deb"
dpkg-deb --root-owner-group -Zxz --build "$stage" "$deb" >/dev/null
printf '%s\n' "$deb"
