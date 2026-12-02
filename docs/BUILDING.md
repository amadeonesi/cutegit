# Building

## What you need

CuteGit compiles against **cutefish-toolkit**; **cutefish-webkit** is an
optional extra for the embedded github.com drawer. The other Cutefish
repositories (core, compositor, file manager and so on) are not needed to
build, only to run: the app opens a Wayland window, so it has to run inside a
Cutefish session, or any Wayland session that has the toolkit's protocols.
The Cutefish docs only promise the former.

Requirements, from <https://cutefish.org/docs/building>:

- Debian 13 (trixie) is the tested platform. Other distributions work if they
  ship the same library versions: Wayland 1.23+, wayland-protocols 1.39+,
  PipeWire 0.3.65+, CMake 3.22+. Ubuntu 24.04's packages are older than that,
  so use Debian 13, a Debian 13 container or VM, or a newer distribution.
- A C++20 compiler, and Clang, which builds Skia.
- A GPU with an EGL and OpenGL ES 2 driver. Virtual machines need a
  3D-capable display device, such as virtio-gpu with virgl.
- Network access before building: the toolkit downloads a pinned Skia.
- Git, which CuteGit runs for repository operations, and curl at runtime for
  the GitHub account and repository list.
- cutefish-webkit and pkg-config are optional. With them the embedded
  github.com drawer is built; without them CuteGit still builds and the
  drawer offers to open github.com in the browser. The tested packages are
  `pkg-config` and `cutefish-webkit`, for example from the Cutefish APT
  repository.
- Everything installs into `/usr`. Other prefixes do not work, because the
  session starts and trusts programs by their `/usr/bin` paths.

## 1. The toolchain

```sh
scripts/setup-toolchain.sh [workspace]
```

It installs the build dependencies listed in the Cutefish docs, clones
cutefish-toolkit into `workspace` (`~/cutefish` by default), runs
`scripts/fetch-skia.sh`, then configures, builds and installs the toolkit.
Skia makes this the long step.

To do it by hand, use the commands in the script.

## 2. The app

```sh
scripts/build.sh
```

This is `cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr`, a build, and
`sudo cmake --install build`. Then log into **Cutefish (Wayland)** and run
`cutegit`, or open CuteGit from the launcher.

`cutegit --help` and `cutegit --version` work without a session. A repository
path can be given on the command line:

```sh
cutegit ~/src/my-project
cutegit --welcome
```

The build installs `cutegit.desktop`, the CuteGit icon at several hicolor
sizes, and the executable. The icon source is `CuteGit2.png`; the sizes in
`icons/` are checked in, so ImageMagick is not needed to build the app. The
smaller sizes use nearest-neighbour resizing so the launcher and dock icon
stays crisp.

GitHub accounts are kept in `~/.config/cutefish/cutegit-github.json` (mode
`0600`) with the rest of the app's settings in
`~/.config/cutefish/cutegit.conf`.

## 3. Debian package

```sh
scripts/package-deb.sh
```

This builds a Release binary in `build-deb`, stages the executable, desktop
entry, hicolor icons, man page and documentation, then writes an installable
package to `dist/cutegit_<version>-1_<architecture>.deb`. It uses
`dpkg-shlibdeps` (from `dpkg-dev`) to record the Cutefish toolkit and WebKit
dependencies (when the embedded GitHub drawer is built) plus the normal system
libraries, and declares `git` and `curl` as runtime dependencies.

Install with:

```sh
sudo apt install ./dist/cutegit_1.0.0-1_amd64.deb
```

## Uninstall

For a package install, remove it with `sudo apt remove cutegit`. For a manual
build, use:

```sh
xargs -d '\n' sudo rm -f -- < build/install_manifest.txt
```

## Working on it

1. The application id is `cutegit`; it appears in `src/main.cpp`, the
   `.desktop` file and the window's settings file.
2. Put app-wide wiring, menus and keyboard shortcuts in `src/appwindow.cpp`.
3. The repository workspace is `src/views/repositoryview.cpp`: the glass
   command bar, the Changes/History switch and the shared diff. Individual
   pages only draw their own column.
4. Add a new colour as a `CuteColor` enumeration value in
   `src/widgets/colors.h`, numbered from `ColorId::ApplicationFirst`, with its
   light and dark recipes in `colors.cpp`. Do not pick RGB values in a view.
5. Change spacing, sizes and row heights in `src/widgets/metrics.h` rather
   than at use sites.
6. GitHub API calls are in `src/github/githubclient.cpp`; the embedded page
   is in `src/views/githubpanel.cpp`. The page is compiled only when
   `pkg-config --exists cutefish-webkit` finds the WebKit package.
7. For translations, add `po/` and call `cutefish_add_translations`, as the
   Cutefish calculator's `CMakeLists.txt` does.
8. GUI changes should be checked in a real Cutefish session. The window's
   header, glass items and text rendering depend on the compositor and the
   toolkit's fonts.

The Cutefish workspace repository has an `AGENTS.md` with the project's
conventions: SPDX headers, comments only for what the code cannot say, files
under about 1000 lines, and a GUI change is not done until it has run in a
real Cutefish session.
