# Design rules

How CuteGit follows <https://cutefish.org/docs/design-rules/>, rule by rule,
and what has not been checked. "Toolkit" means the control draws it; "Settings
widget" means a file in `src/widgets/`, written in the style of
cutefishos/settings.

| Rule | How it is met |
| --- | --- |
| **Restraint** | One workspace, one hierarchy: a command bar, a Changes/History column and the diff. The only accent is `Highlight`, on the selected tab, primary commit button and focus rings. Diff green and red are semantic, not decoration. No glows, badges or effects of our own. |
| **Pixel grid** | Nothing is drawn by hand except surfaces and hairlines: the command bar, panels, action group, selection rows and diff backgrounds. Text, icons, fields, tabs, scroll bars and dialogs are toolkit controls. Surfaces and separators go through `Painter` and snap to device pixels. |
| **Color** | Views name `ColorId` and app `CuteColor` roles only; `colors.cpp` defines their light and dark recipes. No view picks an RGB value. Diff additions, deletions and hunks use three semantic roles, all defined in `colors.cpp`. |
| **Corners** | Panels and the diff card use `theme.bigRadius` (12). The command bar's action group and branch chip use the theme's medium or small radius, and the window keeps `windowRadius` (14). Row highlight corners are rounded by `ChangeRow`, `CommitRow` and the toolkit's segmented control. |
| **Insets in a rounded container** | Lists in `Panel` are clipped to the panel's 12-unit radius. Rows reach the panel's edges and take the corners; the scroll bar is inset independently with `setBottomCornerRadius`. |
| **Cards and rows** | The command bar is a 68-high glass strip split into repository, branch, sync and action areas. The workspace column is 300 wide. File rows are 52 high, branch rows 34, commit rows 68 and the commit form is at the bottom of the Changes column. Panel padding is 16. |
| **Dialogs** | Clone, create-repository, branch and Preferences forms use `ui::DialogWindow` and `ui::DialogButton`. About uses `ui::AboutDialog`; destructive discard and repository removal use `ui::ConfirmDialog`. No hand-built headers or second designs. |
| **Menus and popups** | The app menu bar, repository picker, branch picker and context menus are `ui::Menu` with its default metrics. Branch and repository menus can scroll where the list is long. Nothing is changed per menu. |
| **GitHub drawer** | The embedded github.com page is a right-hand `Panel` below the command bar, with a 54-high toolbar of toolkit round buttons and labels. It overlays the workspace rather than changing the column rhythm. Its web contents are the site's own; the app does not restyle the page. |
| **Account forms** | GitHub account and repository setup are `ui::DialogWindow` forms, using `DialogButton`, `ComboBox`, `TextField`, `SearchField` and a `ScrollView`. Tokens are password fields. Changed-file and commit lists keep their normal styling. |
| **Scroll bars** | Every long region is a `ScrollView` with toolkit scroll bars. The page never draws a bar or chooses a width by hand. The welcome page uses the window's bottom corner radius. |
| **Tab bars** | `ui::TabBar` is not used. The Changes/History switch is a toolkit `SegmentedControl`; both pages share one diff surface in the workspace. |
| **Glass** | The window background is opaque: it does not request compositor blur. Glass is limited to translucent surface roles (`GlassHeader`, `GlassSurface`, `GlassPanel`) over that opaque background: the command bar, action group, branch chip and the two left panels. The diff card stays nearly opaque for code readability. |

## Not checked

- **Scales 1.75 and 2.** The app has been run at 1x in a Cutefish Wayland
  session. Cutefish's layout tests check 1, 1.75 and 2; CuteGit has no such
  tests. Check the two columns and the command bar at 1.75 by hand.
- **Every flow.** Opening, viewing a diff, switching tabs, the embedded
  github.com drawer, and the account and repository dialog layouts were
  checked. Clone, create-repository, preferences, branch creation, staging,
  commit, discard, fetch, pull and push type-check and drive `git` through
  the same command path, but were not all exercised in a real session in
  this pass. GitHub network flows need a real token to exercise end to end.
- **Translations.** Strings go through `tr()`, but no catalog or `po/`
  directory is installed yet.
- **Section spacing.** The design rules describe cards standing 12 apart.
  CuteGit uses 14 (`metrics::panelGap`) between the workspace column panels
  and 16 around the workspace cards; this is tuned to the command-bar layout
  rather than a pure Settings page.
- **The icon.** `CuteGit.png` is installed at 1024 and scaled copies at 16
  through 512 in hicolor, and is used in About and on the welcome page. The
  desktop entry names `cutegit`; if an older session caches the icon theme,
  log out and back in or clear the icon cache.

## Layout map

- Native `WindowHeader`: window controls and the title.
- Command bar, 68 high: current repository (left, 300 wide), current branch,
  sync status, Fetch/Pull/Push and Preferences.
- Left workspace column, 300 wide: Changes/History segmented control, changed
  files or commits, and the commit form on Changes.
- Diff card: the selected working-tree file or commit, with path, state,
  additions/deletions and a discard action.
- Welcome page: the CuteGit icon, the three ways to open a repository, and
  recent repositories.
