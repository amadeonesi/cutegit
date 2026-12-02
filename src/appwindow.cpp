// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "appwindow.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <utility>
#include <vector>

#include "base/i18n.h"
#include "base/paths.h"
#include "base/process.h"
#include "base/strings.h"
#include "dialogs/dialogs.h"
#include "ui/about_dialog.h"
#include "ui/application.h"
#include "ui/cell_layout.h"
#include "ui/color_mixer.h"
#include "ui/color_provider.h"
#include "ui/event.h"
#include "ui/dialog_window.h"
#include "ui/file_chooser.h"
#include "ui/icon.h"
#include "ui/keys.h"
#include "ui/label.h"
#include "ui/menu.h"
#include "ui/painter.h"
#include "ui/theme.h"
#include "ui/toast.h"
#include "ui/window_header.h"
#include "views/changespage.h"
#include "views/githubpanel.h"
#include "views/historypage.h"
#include "views/repositoryview.h"
#include "views/welcomeview.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

namespace {

constexpr const char* kProjectLink = "https://github.com/amadeonesi.github.io/sitio";
constexpr const char* kGitHubTokenUrl =
        "https://github.com/settings/tokens/new?scopes=repo,read:user&description=CuteGit";

std::string trimmed(std::string_view text)
{
    return std::string(cutefish::base::strings::trimmed(text));
}

class MainArea : public View
{
public:
    MainArea()
        : welcome(addChild<WelcomeView>())
        , repository(addChild<RepositoryView>())
    {
        setName("main");
        repository->setVisible(false);
    }

    WelcomeView* welcome;
    RepositoryView* repository;

protected:
    void layout() override
    {
        const double top = metrics::headerHeight;
        const double height = std::max(0.0, geometry().height - top);
        welcome->setGeometry({0, top, geometry().width, height});
        repository->setGeometry({0, top, geometry().width, height});
    }

    void paint(Painter& painter) override
    {
        if (welcome->isVisible())
            painter.fillRect(localRect(), Theme::current().background);
    }
};

} // namespace

class AppWindow::Root : public View
{
public:
    Root()
        : mainArea(addChild<MainArea>())
        , gitHubPanel(addChild<GitHubPanel>())
        , header(addChild<WindowHeader>(metrics::headerHeight))
    {
        setName("root");
        header->setName("header");
        header->setContentUnderButtons(true);
        title = header->setContent<Label>("CuteGit");
        title->setName("title");
        title->setFontSize(12);
        title->setWeight(600);
        title->setTextAlignment(Label::TextAlignment::Center);
        title->setVerticallyCentered(true);
    }

    std::function<void()> onLayout;
    MainArea* mainArea;
    GitHubPanel* gitHubPanel;
    WindowHeader* header;
    Label* title;

protected:
    void layout() override
    {
        const Window* window = this->window();
        mainArea->setGeometry(localRect());
        const double panelWidth = std::min(420.0, std::max(360.0, geometry().width * 0.36));
        const double panelTop = metrics::headerHeight
                + (mainArea->repository->isVisible() ? metrics::commandBarHeight + 8 : 8);
        gitHubPanel->setGeometry({geometry().width - panelWidth - 8, panelTop, panelWidth,
                                  std::max(0.0, geometry().height - panelTop - 8)});
        header->setGeometry({0, 0, geometry().width, metrics::headerHeight});
        const bool active = !window || window->isActive();
        title->setColor(active ? withAlpha(ColorId::Text, 0.85) : ColorRecipe(Theme::current().disabledText));
        if (onLayout)
            onLayout();
    }
};

AppWindow::AppWindow()
    : m_commands(&Application::instance()->loop())
    , m_git(&m_commands)
    , m_gitHubClient(&m_commands)
    , m_preferences(loadPreferences())
{
    m_window.setTitle(tr("CuteGit"));
    m_window.resize({1280, 840});
    m_window.setMinimumSize({1000, 700});
    m_window.setRestoresSize("main");

    auto root = std::make_unique<Root>();
    m_root = root.get();
    m_welcome = root->mainArea->welcome;
    m_repositoryView = root->mainArea->repository;
    m_gitHubPanel = root->gitHubPanel;
    m_window.setContentView(std::move(root));

    m_root->onLayout = [this] { updateBackground(); };
    m_window.onActiveChanged = [this] {
        m_window.requestLayout();
        m_root->requestPaint();
        updateBackground();
    };
    m_window.onStatesChanged = [this] {
        m_root->requestLayout();
        updateBackground();
    };

    m_welcome->onAddLocalRepository = [this] { openLocalRepository(); };
    m_welcome->onCloneRepository = [this] { openCloneDialog(); };
    m_welcome->onCreateRepository = [this] { openNewRepositoryDialog(); };
    m_welcome->onGitHub = [this] { openGitHubSetup(); };
    m_welcome->onOpenRecent = [this](std::string path) { openRepository(path); };

    m_gitHubPanel->onCloseRequested = [this] { m_root->requestLayout(); };
    m_gitHubPanel->onAccountsRequested = [this] { openGitHubAccounts(); };

    RepositoryView* repository = m_repositoryView;
    repository->onRepositoryMenu = [this](View* anchor) { showRepositoryMenu(anchor); };
    repository->onBranchMenu = [this](View* anchor) { showBranchMenu(anchor); };
    repository->onNewBranch = [this] { openBranchDialog(); };
    repository->onFetch = [this] { m_git.fetch(); };
    repository->onPull = [this] { m_git.pull(); };
    repository->onPush = [this] { m_git.push(); };
    repository->onPreferences = [this] { openPreferences(); };
    repository->onGitHub = [this] { toggleGitHubPanel(); };
    repository->onConnectRemote = [this] { openRemoteDialog(); };
    repository->onDiscard = [this](const Change& change) { confirmDiscard(change); };
    repository->setWorkingDiffLoader([this](const Change& change, GitService::DiffCallback done) {
        m_git.loadWorkingDiff(change, std::move(done));
    });
    repository->setCommitDiffLoader([this](const Commit& commit, GitService::DiffCallback done) {
        m_git.loadCommitDiff(commit, std::move(done));
    });

    ChangesPage* changes = repository->changesPage();
    changes->onToggleStaged = [this](const Change& change) { m_git.toggleStaged(change); };
    changes->onStageAll = [this] { m_git.stageAll(); };
    changes->onUnstageAll = [this] { m_git.unstageAll(); };
    changes->onCommit = [this](std::string summary, std::string description) {
        requestCommit(std::move(summary), std::move(description));
    };

    m_gitHubAccounts = loadGitHubAccounts();
    std::string active = activeGitHubLogin();
    if (m_gitHubAccounts.empty()) {
        if (!active.empty())
            setActiveGitHubLogin({});
    } else if (std::none_of(m_gitHubAccounts.begin(), m_gitHubAccounts.end(),
                            [&active](const GitHubAccount& account) { return account.login == active; })) {
        active = m_gitHubAccounts.front().login;
        setActiveGitHubLogin(active);
    }
    applyGitHubAccount();

    m_git.onChanged = [this] { syncGitState(); };
    m_git.onNotice = [this](std::string message, bool error) { showToast(std::move(message), error); };

    buildMainMenu();
    updateMenus();
    refreshRecents();
    showWelcomeScreen();

    m_window.addShortcut(ControlModifier, key::letter('q'), [] { Application::instance()->quit(); });
    m_window.addShortcut(ControlModifier, key::letter('o'), [this] { openLocalRepository(); });
    m_window.addShortcut(ControlModifier | ShiftModifier, key::letter('o'), [this] { openCloneDialog(); });
    m_window.addShortcut(ControlModifier, key::letter('n'), [this] { openNewRepositoryDialog(); });
    m_window.addShortcut(ControlModifier, key::letter('b'), [this] { openBranchDialog(); });
    m_window.addShortcut(ControlModifier, key::letter(','), [this] { openPreferences(); });
    m_window.addShortcut(ControlModifier, key::letter('r'), [this] { if (m_git.isOpen()) m_git.refresh(); });
    m_window.addShortcut(ControlModifier, key::letter('1'), [this] { m_repositoryView->setTab(0); });
    m_window.addShortcut(ControlModifier, key::letter('2'), [this] { m_repositoryView->setTab(1); });
    m_window.addShortcut(ControlModifier | ShiftModifier, key::letter('g'),
                         [this] { toggleGitHubPanel(); });
    m_window.addShortcut(ControlModifier | ShiftModifier, key::letter('a'),
                         [this] { openGitHubAccounts(); });
    m_window.addShortcut(ControlModifier, key::Return, [this] {
        if (m_git.isOpen() && m_repositoryView->isVisible())
            m_repositoryView->changesPage()->submitCommit();
    });
}

AppWindow::~AppWindow()
{
    m_git.onChanged = {};
    m_git.onNotice = {};
    m_window.setMainMenu(nullptr);
}

void AppWindow::start(std::string initialPath, bool welcomeOnly)
{
    m_window.show();
    updateBackground();
    refreshRecents();

    if (welcomeOnly) {
        showWelcomeScreen();
        return;
    }

    std::string path = std::move(initialPath);
    if (path.empty() && m_preferences.openLastRepository)
        path = lastRepository();
    if (path.empty()) {
        showWelcomeScreen();
        return;
    }
    openRepository(path);
}

void AppWindow::toggleGitHubPanel()
{
    if (!m_gitHubPanel)
        return;
    if (m_gitHubPanel->isShowing())
        m_gitHubPanel->closePanel();
    else
        m_gitHubPanel->open();
    m_root->requestLayout();
    m_root->requestPaint();
}

void AppWindow::showGitHubPanel(std::string url)
{
    if (!m_gitHubPanel)
        return;
    m_gitHubPanel->open(std::move(url));
    m_root->requestLayout();
    m_root->requestPaint();
}

void AppWindow::openGitHubSetup()
{
    if (activeGitHubAccount())
        openGitHubRepositories();
    else
        openGitHubAccounts();
}

GitHubAccount* AppWindow::activeGitHubAccount()
{
    const std::string active = activeGitHubLogin();
    for (GitHubAccount& account : m_gitHubAccounts) {
        if (account.login == active)
            return &account;
    }
    if (!m_gitHubAccounts.empty()) {
        setActiveGitHubLogin(m_gitHubAccounts.front().login);
        return &m_gitHubAccounts.front();
    }
    return nullptr;
}

void AppWindow::applyGitHubAccount()
{
    if (GitHubAccount* account = activeGitHubAccount())
        m_git.setGitHubToken(account->login, account->token);
    else
        m_git.setGitHubToken({}, {});
}

void AppWindow::openGitHubAccounts()
{
    std::string active = activeGitHubLogin();
    if (active.empty() && !m_gitHubAccounts.empty())
        active = m_gitHubAccounts.front().login;

    if (m_gitHubAccountDialog && m_gitHubAccountDialog->isOpen()) {
        m_gitHubAccountDialog->setAccounts(m_gitHubAccounts, active);
        m_gitHubAccountDialog->show();
        return;
    }

    m_gitHubAccountDialog = std::make_unique<GitHubAccountDialog>(&m_window, m_gitHubAccounts, active);
    m_gitHubAccountDialog->onConnect = [this](std::string token) {
        connectGitHubToken(std::move(token));
    };
    m_gitHubAccountDialog->onActivate = [this](std::string login) {
        activateGitHubAccount(std::move(login));
    };
    m_gitHubAccountDialog->onRemove = [this](std::string login) {
        removeGitHubAccount(std::move(login));
    };
    m_gitHubAccountDialog->onOpenTokenPage = [] {
        cutefish::base::Process::startDetached("xdg-open", {kGitHubTokenUrl});
    };
    m_gitHubAccountDialog->show();
}

void AppWindow::connectGitHubToken(std::string token)
{
    if (!m_gitHubAccountDialog)
        return;
    m_gitHubAccountDialog->setBusy(true);
    // Keep the token alive in its own copy. Moving it into the callback in
    // the same call that passes it to fetchUser lets the unspecified
    // argument order read a moved-from string.
    const std::string savedToken = token;
    m_gitHubClient.fetchUser(savedToken, [this, savedToken](bool success, std::string error,
                                                            GitHubAccount account) {
        if (!m_gitHubAccountDialog)
            return;
        if (!success) {
            m_gitHubAccountDialog->setBusy(false);
            m_gitHubAccountDialog->setError(std::move(error));
            return;
        }
        account.token = savedToken;
        const auto existing = std::find_if(m_gitHubAccounts.begin(), m_gitHubAccounts.end(),
                                           [&account](const GitHubAccount& item) {
                                               return item.login == account.login;
                                           });
        if (existing != m_gitHubAccounts.end())
            *existing = account;
        else
            m_gitHubAccounts.push_back(account);
        saveGitHubAccounts(m_gitHubAccounts);
        setActiveGitHubLogin(account.login);
        applyGitHubAccount();
        if (m_gitHubAccountDialog->isOpen())
            m_gitHubAccountDialog->close();
        showToast(tr("Connected to GitHub as @") + account.login + ".");
        openGitHubRepositories();
    });
}

void AppWindow::activateGitHubAccount(std::string login)
{
    if (login.empty())
        return;
    setActiveGitHubLogin(login);
    applyGitHubAccount();
    showToast(tr("Using the GitHub account @") + login + ".");
}

void AppWindow::removeGitHubAccount(std::string login)
{
    const auto found = std::find_if(m_gitHubAccounts.begin(), m_gitHubAccounts.end(),
                                    [&login](const GitHubAccount& account) { return account.login == login; });
    if (found == m_gitHubAccounts.end())
        return;
    const bool wasActive = activeGitHubLogin() == login;
    m_gitHubAccounts.erase(found);
    saveGitHubAccounts(m_gitHubAccounts);
    if (wasActive) {
        const std::string next = m_gitHubAccounts.empty() ? std::string() : m_gitHubAccounts.front().login;
        setActiveGitHubLogin(next);
    }
    applyGitHubAccount();
    if (m_gitHubAccountDialog && m_gitHubAccountDialog->isOpen())
        m_gitHubAccountDialog->setAccounts(m_gitHubAccounts, activeGitHubLogin());
    if (m_gitHubRepositoriesDialog && m_gitHubRepositoriesDialog->isOpen())
        m_gitHubRepositoriesDialog->close();
    showToast(tr("Removed the GitHub account @") + login + ".");
}

void AppWindow::openGitHubRepositories()
{
    GitHubAccount* account = activeGitHubAccount();
    if (!account) {
        openGitHubAccounts();
        return;
    }
    if (m_gitHubRepositoriesDialog && m_gitHubRepositoriesDialog->isOpen())
        m_gitHubRepositoriesDialog->close();
    m_gitHubRepositoriesDialog = std::make_unique<GitHubRepositoriesDialog>(&m_window, account->login);
    m_gitHubRepositoriesDialog->onCloneRequested = [this](const GitHubRepository& repository) {
        cloneGitHubRepository(repository);
    };
    m_gitHubRepositoriesDialog->onRefreshRequested = [this] { fetchGitHubRepositories(); };
    m_gitHubRepositoriesDialog->show();
    fetchGitHubRepositories();
}

void AppWindow::fetchGitHubRepositories()
{
    GitHubAccount* account = activeGitHubAccount();
    if (!account || !m_gitHubRepositoriesDialog || !m_gitHubRepositoriesDialog->isOpen())
        return;
    const uint64_t request = ++m_gitHubRequest;
    m_gitHubRepositoriesDialog->setBusy(true);
    GitHubAccount copy = *account;
    m_gitHubClient.fetchRepositories(copy, [this, request](bool success, std::string error,
                                                            std::vector<GitHubRepository> repositories) {
        if (request != m_gitHubRequest || !m_gitHubRepositoriesDialog || !m_gitHubRepositoriesDialog->isOpen())
            return;
        if (success)
            m_gitHubRepositoriesDialog->setRepositories(std::move(repositories));
        else
            m_gitHubRepositoriesDialog->setError(std::move(error));
    });
}

void AppWindow::cloneGitHubRepository(const GitHubRepository& repository)
{
    const std::filesystem::path destination =
            std::filesystem::path(m_preferences.clonePath) / repository.name;
    openCloneDialog(repository.cloneUrl, destination.string());
}

void AppWindow::openRepository(const std::string& path)
{
    if (path.empty())
        return;
    m_git.openRepository(path, [this](bool success, std::string message) {
        if (!success) {
            showToast(std::move(message), true);
            if (!m_git.isOpen())
                showWelcomeScreen();
        }
    });
}

void AppWindow::syncGitState()
{
    const RepositoryState& state = m_git.state();
    if (state.valid) {
        const bool newRepository = state.path != m_shownRepoPath;
        if (newRepository) {
            m_shownRepoPath = state.path;
            rememberRepository(state.path);
            refreshRecents();
            m_root->title->setText(tr("CuteGit"));
            m_window.setTitle(state.name + " — CuteGit");
            m_repositoryView->changesPage()->clearComposer();
            m_repositoryView->setTab(0);
            showRepositoryScreen();
        }
        m_repositoryView->setState(state);
        updateMenus();
        if (newRepository)
            m_root->requestLayout();
    } else {
        m_shownRepoPath.clear();
        m_root->title->setText(tr("CuteGit"));
        m_window.setTitle(tr("CuteGit"));
        showWelcomeScreen();
        updateMenus();
    }
}

void AppWindow::showRepositoryScreen()
{
    m_welcome->setVisible(false);
    m_repositoryView->setVisible(true);
    m_root->mainArea->requestLayout();
    m_root->requestPaint();
}

void AppWindow::showWelcomeScreen()
{
    m_welcome->setVisible(true);
    m_repositoryView->setVisible(false);
    refreshRecents();
    m_root->mainArea->requestLayout();
    m_root->requestPaint();
}

void AppWindow::refreshRecents()
{
    m_welcome->setRecentRepositories(recentRepositories());
}

void AppWindow::updateBackground()
{
    if (!m_root)
        return;
    // The window's own background stays opaque; individual tools and panels
    // may still tint their surfaces like glass.
    m_window.setBackgroundGlass(std::nullopt);
    m_window.setBackgroundColor(ColorRecipe(ColorId::Background));
}

void AppWindow::buildMainMenu()
{
    m_mainMenu = std::make_unique<Menu>();

    Menu* application = m_mainMenu->addSubmenu(tr("CuteGit"));
    application->setRole(MenuRole::Application);
    application->addItem(tr("About CuteGit"), [this] { openAbout(); });
    application->addItem(tr("Preferences..."), [this] { openPreferences(); }, "Ctrl+,");
    application->addSeparator();
    application->addItem(tr("Hide CuteGit"), [this] { m_window.hideApplication(); });
    application->addSeparator();
    application->addItem(tr("Quit CuteGit"), [] { Application::instance()->quit(); }, "Ctrl+Q");

    m_repositoryMenu = m_mainMenu->addSubmenu(tr("Repository"));
    m_repositoryMenu->addItem(tr("Add Local Repository..."), [this] { openLocalRepository(); }, "Ctrl+O");
    m_repositoryMenu->addItem(tr("Create New Repository..."), [this] { openNewRepositoryDialog(); }, "Ctrl+N");
    m_repositoryMenu->addItem(tr("Clone Repository..."), [this] { openCloneDialog(); }, "Ctrl+Shift+O");
    m_repositoryMenu->addSeparator();
    m_fetchItem = m_repositoryMenu->addItem(tr("Fetch"), [this] { m_git.fetch(); }, "Ctrl+Shift+F");
    m_pullItem = m_repositoryMenu->addItem(tr("Pull"), [this] { m_git.pull(); });
    m_pushItem = m_repositoryMenu->addItem(tr("Push"), [this] { m_git.push(); });
    m_refreshItem = m_repositoryMenu->addItem(tr("Refresh"), [this] { if (m_git.isOpen()) m_git.refresh(); },
                                              "Ctrl+R");
    m_remoteItem = m_repositoryMenu->addItem(tr("Set Up Remote..."), [this] { openRemoteDialog(); });
    m_repositoryMenu->addSeparator();
    m_showInFolderItem = m_repositoryMenu->addItem(tr("Show in File Manager"), [this] { showInFileManager(); });
    m_repositoryMenu->addSeparator();
    m_removeItem = m_repositoryMenu->addItem(tr("Remove from CuteGit..."),
                                             [this] { removeCurrentRepository(); });

    m_branchMenu = m_mainMenu->addSubmenu(tr("Branch"));
    m_newBranchItem = m_branchMenu->addItem(tr("New Branch..."), [this] { openBranchDialog(); }, "Ctrl+B");
    m_branchMenu->addSeparator();
    m_switchBranchMenu = m_branchMenu->addSubmenu(tr("Switch Branch"));
    m_switchBranchMenu->onAboutToShow = [this] {
        m_switchBranchMenu->clear();
        const RepositoryState& state = m_git.state();
        std::vector<Branch> branches = state.branches;
        std::stable_sort(branches.begin(), branches.end(), [](const Branch& a, const Branch& b) {
            if (a.current != b.current)
                return a.current;
            return a.name < b.name;
        });
        if (branches.empty()) {
            const size_t item = m_switchBranchMenu->addItem(tr("No branches"), [] {});
            m_switchBranchMenu->setItemEnabled(item, false);
            return;
        }
        for (const Branch& branch : branches) {
            const size_t item = m_switchBranchMenu->addItem(branch.name,
                                                            [this, name = branch.name] {
                                                                m_git.checkoutBranch(name);
                                                            });
            m_switchBranchMenu->setItemGlyph(item, "git-branch");
            m_switchBranchMenu->setItemChecked(item, branch.current);
            m_switchBranchMenu->setItemMaximumWidth(item, 260);
        }
    };

    Menu* gitHubMenu = m_mainMenu->addSubmenu(tr("GitHub"));
    gitHubMenu->addItem(tr("Open GitHub.com"), [this] { toggleGitHubPanel(); }, "Ctrl+Shift+G");
    gitHubMenu->addItem(tr("Accounts..."), [this] { openGitHubAccounts(); }, "Ctrl+Shift+A");
    gitHubMenu->addItem(tr("Repositories..."), [this] { openGitHubRepositories(); });
    gitHubMenu->addSeparator();
    gitHubMenu->addItem(tr("Open github.com in Browser"), [] {
        cutefish::base::Process::startDetached("xdg-open", {"https://github.com"});
    });

    m_viewMenu = m_mainMenu->addSubmenu(tr("View"));
    m_changesItem = m_viewMenu->addItem(tr("Changes"), [this] { m_repositoryView->setTab(0); }, "Ctrl+1");
    m_historyItem = m_viewMenu->addItem(tr("History"), [this] { m_repositoryView->setTab(1); }, "Ctrl+2");

    Menu* windowMenu = m_mainMenu->addSubmenu(tr("Window"));
    windowMenu->setRole(MenuRole::Windows);
    windowMenu->addItem(tr("Minimize"), [this] { m_window.minimize(); });

    Menu* helpMenu = m_mainMenu->addSubmenu(tr("Help"));
    helpMenu->addItem(tr("CuteGit on GitHub"), [this] { openUserLink(); });
    helpMenu->addItem(tr("About CuteGit"), [this] { openAbout(); });

    m_window.setMainMenu(m_mainMenu.get());
}

void AppWindow::updateMenus()
{
    if (!m_repositoryMenu)
        return;
    const RepositoryState& state = m_git.state();
    const bool repository = state.valid;
    const bool ready = repository && !state.loading && !state.busy;
    m_repositoryMenu->setItemEnabled(m_fetchItem, ready && !state.remoteUrl.empty());
    m_repositoryMenu->setItemEnabled(m_pullItem, ready && !state.upstream.empty());
    m_repositoryMenu->setItemEnabled(m_pushItem, ready && !state.remoteUrl.empty() && state.hasHead);
    m_repositoryMenu->setItemEnabled(m_refreshItem, repository);
    m_repositoryMenu->setItemEnabled(m_remoteItem, repository);
    m_repositoryMenu->setItemEnabled(m_showInFolderItem, repository);
    m_repositoryMenu->setItemEnabled(m_removeItem, repository);
    m_branchMenu->setItemEnabled(m_newBranchItem, ready);
    if (m_viewMenu) {
        m_viewMenu->setItemEnabled(m_changesItem, repository);
        m_viewMenu->setItemEnabled(m_historyItem, repository);
    }
}

void AppWindow::openLocalRepository()
{
    if (m_openChooser && m_openChooser->isOpen())
        return;
    m_openChooser = std::make_unique<FileChooser>(&m_window);
    m_openChooser->setMode(FileChooser::Mode::OpenFolder);
    m_openChooser->setTitle(tr("Add Local Repository"));
    m_openChooser->setAcceptLabel(tr("Add Repository"));
    m_openChooser->setCurrentFolder(cutefish::base::paths::home());
    m_openChooser->onAccepted = [this](const std::vector<std::string>& paths, const std::string&) {
        if (!paths.empty())
            openRepository(paths.front());
    };
    m_openChooser->open();
}

void AppWindow::openCloneDialog()
{
    openCloneDialog({}, {});
}

void AppWindow::openCloneDialog(std::string url, std::string path)
{
    if (m_cloneInProgress) {
        showToast(tr("A clone is already in progress."), true);
        return;
    }
    if (m_cloneDialog && m_cloneDialog->isOpen()) {
        if (!url.empty())
            m_cloneDialog->setSource(std::move(url), std::move(path));
        m_cloneDialog->show();
        return;
    }
    m_cloneDialog = std::make_unique<CloneDialog>(&m_window, m_preferences.clonePath);
    if (!url.empty())
        m_cloneDialog->setSource(std::move(url), std::move(path));
    m_cloneDialog->onCloneRequested = [this](std::string url, std::string path) {
        m_cloneInProgress = true;
        m_git.cloneRepository(
                std::move(url), std::move(path),
                [this](std::string message) {
                    if (m_cloneDialog)
                        m_cloneDialog->setProgress(std::move(message));
                },
                [this](bool success, std::string message) {
                    m_cloneInProgress = false;
                    if (success) {
                        if (m_cloneDialog)
                            m_cloneDialog->close();
                        showToast(tr("Repository cloned."));
                    } else if (m_cloneDialog && m_cloneDialog->isOpen()) {
                        m_cloneDialog->setError(std::move(message));
                    } else {
                        showToast(std::move(message), true);
                    }
                });
    };
    m_cloneDialog->show();
}

void AppWindow::openNewRepositoryDialog()
{
    if (m_newRepositoryDialog && m_newRepositoryDialog->isOpen()) {
        m_newRepositoryDialog->show();
        return;
    }
    m_newRepositoryDialog = std::make_unique<NewRepositoryDialog>(&m_window, m_preferences.clonePath);
    m_newRepositoryDialog->onAccepted = [this](std::string parent, std::string name) {
        m_git.createRepository(std::move(parent), std::move(name), [this](bool success, std::string message) {
            if (success)
                showToast(tr("Repository created."));
            else
                showToast(std::move(message), true);
        });
    };
    m_newRepositoryDialog->show();
}

void AppWindow::openBranchDialog()
{
    if (!m_git.isOpen())
        return;
    if (m_branchDialog && m_branchDialog->isOpen()) {
        m_branchDialog->show();
        return;
    }
    m_branchDialog = std::make_unique<BranchDialog>(&m_window, m_git.state().headBranch);
    m_branchDialog->onAccepted = [this](std::string name) {
        m_git.createBranch(std::move(name));
    };
    m_branchDialog->show();
}

std::string AppWindow::gitIdentityValue(const std::string& key)
{
    CommandResult result = m_commands.runSync("git", {"config", "--get", key}, cutefish::base::paths::home(),
                                               {}, 3000);
    return result.ok() ? trimmed(result.output) : std::string();
}

void AppWindow::openPreferences()
{
    if (m_preferencesDialog && m_preferencesDialog->isOpen()) {
        m_preferencesDialog->show();
        return;
    }
    Preferences preferences = loadPreferences();
    if (preferences.authorName.empty())
        preferences.authorName = gitIdentityValue("user.name");
    if (preferences.authorEmail.empty())
        preferences.authorEmail = gitIdentityValue("user.email");
    m_preferencesDialog = std::make_unique<PreferencesDialog>(&m_window, preferences);
    m_preferencesDialog->onSave = [this](Preferences saved) { applyPreferences(saved); };
    m_preferencesDialog->show();
}

void AppWindow::applyPreferences(const Preferences& preferences)
{
    m_preferences = preferences;
    savePreferences(preferences);

    // Git writes the global config through one lock file. These must be
    // sequential; launching both config writes at once makes the second see
    // the first's .gitconfig.lock.
    std::vector<std::pair<const char*, std::string>> configs;
    if (!preferences.authorName.empty())
        configs.push_back({"user.name", preferences.authorName});
    if (!preferences.authorEmail.empty())
        configs.push_back({"user.email", preferences.authorEmail});

    for (const auto& [key, value] : configs) {
        const CommandResult result = m_commands.runSync(
                "git", {"config", "--global", key, value}, cutefish::base::paths::home(), {}, 5000);
        if (!result.ok()) {
            const std::string message = result.error.empty() ? result.output : result.error;
            showToast(message.empty() ? tr("Could not save the Git identity.") : trimmed(message), true);
            return;
        }
    }

    showToast(tr("Preferences saved."));
    if (m_git.isOpen())
        m_git.refresh();
}

void AppWindow::openAbout()
{
    if (m_about) {
        m_about->show();
        return;
    }
    m_about = std::make_unique<AboutDialog>(&m_window);
    m_about->setName("CuteGit");
    m_about->setDescription(tr("A native Git client for Cutefish. Made by Amadeo Nesi."));
    const std::string icon = themeIconPath("cutegit", 64);
    m_about->setIconSource(icon.empty() ? CUTEGIT_ICON_PATH : "cutegit");
    m_about->setLink(kProjectLink);
    m_about->show();
}

void AppWindow::showRepositoryMenu(View* anchor)
{
    m_repoPickerMenu = std::make_unique<Menu>();
    Menu* menu = m_repoPickerMenu.get();
    menu->setMinimumWidth(250);
    const std::string current = m_git.isOpen() ? m_git.state().path : std::string();
    for (const std::string& path : recentRepositories()) {
        const size_t item = menu->addItem(path, [this, path] { openRepository(path); });
        menu->setItemGlyph(item, "repository");
        menu->setItemChecked(item, path == current);
        menu->setItemMaximumWidth(item, 320);
    }
    if (!recentRepositories().empty())
        menu->addSeparator();
    menu->addItem(tr("Add Local Repository..."), [this] { openLocalRepository(); });
    menu->addItem(tr("Clone Repository..."), [this] { openCloneDialog(); });
    menu->addItem(tr("Create New Repository..."), [this] { openNewRepositoryDialog(); });
    if (m_git.isOpen()) {
        menu->addSeparator();
        menu->addItem(tr("Show in File Manager"), [this] { showInFileManager(); });
        menu->addItem(tr("Remove from CuteGit..."), [this] { removeCurrentRepository(); });
    }
    menu->popupFor(anchor, 4);
}

void AppWindow::showBranchMenu(View* anchor)
{
    m_branchPickerMenu = std::make_unique<Menu>();
    Menu* menu = m_branchPickerMenu.get();
    menu->setMinimumWidth(200);
    menu->setDropDown(true);
    const RepositoryState& state = m_git.state();
    std::vector<Branch> branches = state.branches;
    std::stable_sort(branches.begin(), branches.end(), [](const Branch& a, const Branch& b) {
        if (a.current != b.current)
            return a.current;
        return a.name < b.name;
    });
    for (const Branch& branch : branches) {
        const size_t item = menu->addItem(branch.name, [this, name = branch.name] { m_git.checkoutBranch(name); });
        menu->setItemGlyph(item, "git-branch");
        menu->setItemChecked(item, branch.current);
        menu->setItemMaximumWidth(item, 260);
    }
    if (!branches.empty())
        menu->addSeparator();
    menu->addItem(tr("New Branch..."), [this] { openBranchDialog(); });
    menu->popupFor(anchor, 4);
}

void AppWindow::confirmDiscard(const Change& change)
{
    m_discardDialog = std::make_unique<ConfirmDialog>(
            &m_window, tr("Discard changes?"),
            tr("Discard the changes to ") + change.path + tr("? This cannot be undone."));
    m_discardDialog->setConfirmText(tr("Discard"));
    m_discardDialog->setDestructive(true);
    m_discardDialog->onAccepted = [this, change] { m_git.discardChange(change); };
    m_discardDialog->show();
}

void AppWindow::requestCommit(std::string summary, std::string description)
{
    if (!m_git.isOpen())
        return;
    // Ask Git now instead of trusting the last status refresh. Preferences
    // can have just written the identity, and the next refresh may still be
    // catching up when Commit is pressed.
    const CommandResult identity = m_commands.runSync(
            "git", {"var", "GIT_AUTHOR_IDENT"}, m_git.state().path, {}, 5000);
    if (!identity.ok()) {
        showToast(tr("Set your Git name and email in Preferences."), true);
        openPreferences();
        return;
    }
    m_git.commit(std::move(summary), std::move(description), [this](bool success, std::string message) {
        if (success)
            m_repositoryView->changesPage()->clearComposer();
        else if (!message.empty())
            showToast(std::move(message), true);
    });
}

void AppWindow::openRemoteDialog()
{
    if (!m_git.isOpen())
        return;
    if (m_remoteDialog && m_remoteDialog->isOpen()) {
        m_remoteDialog->show();
        return;
    }
    const RepositoryState& state = m_git.state();
    std::string suggested;
    if (state.remoteUrl.empty()) {
        if (GitHubAccount* account = activeGitHubAccount())
            suggested = "https://github.com/" + account->login + "/" + state.name + ".git";
    } else {
        suggested = state.remoteUrl;
    }
    m_remoteDialog = std::make_unique<RemoteDialog>(&m_window, state.name, state.remoteUrl, suggested);
    m_remoteDialog->onSave = [this](std::string url) { saveRemote(std::move(url)); };
    m_remoteDialog->show();
}

void AppWindow::saveRemote(std::string url)
{
    if (!m_remoteDialog)
        return;
    m_git.setRemote(std::move(url), [this](bool success, std::string message) {
        if (!m_remoteDialog)
            return;
        if (success)
            m_remoteDialog->close();
        else
            m_remoteDialog->setError(message);
    });
}

void AppWindow::removeCurrentRepository()
{
    if (!m_git.isOpen())
        return;
    const std::string path = m_git.state().path;
    m_removeDialog = std::make_unique<ConfirmDialog>(
            &m_window, tr("Remove this repository?"),
            tr("CuteGit will forget this repository. The files on disk are not changed."));
    m_removeDialog->setConfirmText(tr("Remove"));
    m_removeDialog->onAccepted = [this, path] {
        forgetRepository(path);
        m_git.closeRepository();
        refreshRecents();
    };
    m_removeDialog->show();
}

void AppWindow::showInFileManager()
{
    if (!m_git.isOpen())
        return;
    if (cutefish::base::Process::startDetached("xdg-open", {m_git.state().path}) < 0)
        showToast(tr("The folder could not be opened."), true);
}

void AppWindow::openUserLink()
{
    cutefish::base::Process::startDetached("xdg-open", {kProjectLink});
}

void AppWindow::showToast(std::string message, bool error)
{
    if (message.empty())
        return;
    if (!m_toast)
        m_toast = std::make_unique<Toast>(&m_window);
    m_toast->show(std::move(message), error ? Toast::Long : Toast::Short);
}

} // namespace cutegit
