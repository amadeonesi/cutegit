# CuteGit

<p><img src="CuteGit2.png" width="112" height="112" alt="CuteGit icon"></p>

A native Git client for Cutefish, inspired by the GitHub Desktop workflow and
drawn with cutefish-toolkit. It is C++20 and Wayland-native; there is no
Electron and no built-in browser engine beyond the optional GitHub page
drawer.

Made by [Amadeo Nesi](https://twitter.com/amadeonesi) ·
[GitHub](https://github.com/amadeonesi.github.io/sitio).
Also by DeepSeek V4 Flash 1017, cus why not

## What it does

- Open a local repository, clone one, or create a new one.
- See changed files, stage and unstage them, and read the diff beside the
  list.
- Write a summary and a description, then commit to the current branch.
- Discard a file's changes after a confirmation.
- Browse history and the diff of any commit.
- Switch or create local branches from the branch control.
- Fetch, pull and push the current branch.
- Set or change the repository's `origin` remote from **Repository → Set Up Remote...**,
  with a suggested GitHub URL for the active account.
- Keep a short list of recent repositories and the last repository open at
  launch.
- Set the Git author name and email, and the default clone folder, from
  Preferences.
- Connect one or more GitHub accounts with a personal access token, then
  search their repositories and clone one in a few clicks.
- Keep a small embedded github.com tab in a right-hand drawer, with back,
  forward, reload and open-in-browser controls.
- Follow the Cutefish light and dark themes.

CuteGit drives your installed `git` asynchronously. GitHub accounts use a
personal access token (classic or fine-grained) and the GitHub REST API; the
token is stored in `~/.config/cutefish/cutegit-github.json` with permissions
`0600`, is passed to the API on standard input, and is given to Git as
environment configuration rather than in a remote URL or on its command line.
The embedded page has its own github.com web session; account setup for
CuteGit itself uses a personal access token. Pull requests and issue features
are not part of it yet. Binary changes are named but not rendered, and the
stash list is not shown.

The Cutefish WebKit package is optional at build time. With it CuteGit ships
the embedded github.com drawer; without it the app still builds and the
drawer points you to the browser.

## Build

Install cutefish-toolkit and build against it. [docs/BUILDING.md](docs/BUILDING.md)
has the full steps; on Debian 13:

```sh
scripts/setup-toolchain.sh   # once: dependencies, Skia, cutefish-toolkit
scripts/build.sh             # configure, build, install into /usr
cutegit
```

The app installs as `cutegit`, with `cutegit.desktop` and the CuteGit icons in
the hicolor theme. It opens a Wayland window, so run it in a Cutefish session.

To build an installable package instead:

```sh
scripts/package-deb.sh
```

The `.deb` is written to `dist/`. Install it with
`sudo apt install ./dist/cutegit_1.0.0-1_amd64.deb`.

`cutegit --help` and `cutegit --version` work without a session. Pass a
repository path as an argument to open it directly.

## Where things are

| Part | Where |
| --- | --- |
| Window, native header, menus, dialogs, commands | `src/appwindow.cpp` |
| Repository command bar, Changes/History switch, diff workspace | `src/views/repositoryview.cpp` |
| Changed files and commit form | `src/views/changespage.cpp` |
| Commit list | `src/views/historypage.cpp` |
| Diff surface and parser | `src/views/diffview.cpp`, `src/views/diffpanel.cpp` |
| Welcome and recent repositories | `src/views/welcomeview.cpp` |
| Git commands, status, log and diffs | `src/git/` |
| GitHub accounts, repositories and API calls | `src/github/`, dialogs in `src/dialogs/` |
| Embedded github.com drawer | `src/views/githubpanel.cpp` |
| Reusable buttons, panels, colours and metrics | `src/widgets/` |
| Dialogs for clone, create, branch and preferences | `src/dialogs/` |

[docs/DESIGN-RULES.md](docs/DESIGN-RULES.md) records how the layout follows
the Cutefish design rules and what has not been checked.

## GitHub and trademarks

CuteGit is an independent project. It is not affiliated with, endorsed by or
sponsored by GitHub, Inc., and it is not an official GitHub Desktop product.

GitHub, GitHub Desktop, the GitHub logo and the Octocat are trademarks of
GitHub, Inc. The app uses the GitHub name only to refer to GitHub's service,
API and repositories; the app icon is original fish artwork supplied for this
project and does not use the GitHub logo. The embedded page is GitHub's own
site, loaded in a normal web session; account setup for CuteGit itself uses a
personal access token and GitHub's REST API.

## License

BSD-3-Clause; see [LICENSE](LICENSE). The CuteGit icon is part of this
project. The sizes in `icons/` are nearest-neighbour resizes of
`CuteGit2.png`, so small launcher and dock icons stay crisp instead of being
smoothed. See [SECURITY.md](SECURITY.md) for how tokens are handled.
