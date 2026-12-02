// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "config.h"
#include "git/commandrunner.h"
#include "git/gitservice.h"
#include "github/githubclient.h"
#include "ui/window.h"

namespace cutefish::ui {
class AboutDialog;
class ConfirmDialog;
class FileChooser;
class Menu;
class Toast;
class View;
}
namespace cutegit {
class BranchDialog;
class CloneDialog;
class GitHubAccountDialog;
class GitHubPanel;
class GitHubRepositoriesDialog;
class NewRepositoryDialog;
class PreferencesDialog;
class RemoteDialog;
class RepositoryView;
class WelcomeView;
}

namespace cutegit {

// CuteGit's only window: a native header over the welcome page or the
// repository workspace.
class AppWindow
{
public:
    AppWindow();
    ~AppWindow();

    cutefish::ui::Window& window() { return m_window; }
    void start(std::string initialPath = {}, bool showWelcome = false);
    void toggleGitHubPanel();
    void showGitHubPanel(std::string url = {});

private:
    class Root;

    void buildMainMenu();
    void updateMenus();
    void updateBackground();
    void syncGitState();
    void refreshRecents();
    void showWelcomeScreen();
    void showRepositoryScreen();

    void openRepository(const std::string& path);
    void openLocalRepository();
    void openCloneDialog();
    void openCloneDialog(std::string url, std::string path);
    void openNewRepositoryDialog();
    void openBranchDialog();
    void openPreferences();
    void openAbout();
    void removeCurrentRepository();
    void openRemoteDialog();
    void saveRemote(std::string url);
    void showRepositoryMenu(cutefish::ui::View* anchor);
    void showBranchMenu(cutefish::ui::View* anchor);

    void confirmDiscard(const Change& change);
    void requestCommit(std::string summary, std::string description);
    void applyPreferences(const Preferences& preferences);

    void showToast(std::string message, bool error = false);
    void showInFileManager();
    void openUserLink();
    void openGitHubSetup();
    void openGitHubAccounts();
    void openGitHubRepositories();
    void connectGitHubToken(std::string token);
    void activateGitHubAccount(std::string login);
    void removeGitHubAccount(std::string login);
    void fetchGitHubRepositories();
    void applyGitHubAccount();
    GitHubAccount* activeGitHubAccount();
    void cloneGitHubRepository(const GitHubRepository& repository);
    std::string gitIdentityValue(const std::string& key);

    cutefish::ui::Window m_window;
    Root* m_root = nullptr;
    CommandRunner m_commands;
    GitService m_git;
    GitHubClient m_gitHubClient;
    Preferences m_preferences;
    std::vector<GitHubAccount> m_gitHubAccounts;
    uint64_t m_gitHubRequest = 0;

    std::unique_ptr<cutefish::ui::Toast> m_toast;
    std::unique_ptr<cutefish::ui::Menu> m_mainMenu;
    cutefish::ui::Menu* m_repositoryMenu = nullptr;
    cutefish::ui::Menu* m_branchMenu = nullptr;
    cutefish::ui::Menu* m_switchBranchMenu = nullptr;
    cutefish::ui::Menu* m_viewMenu = nullptr;
    std::unique_ptr<cutefish::ui::Menu> m_repoPickerMenu;
    std::unique_ptr<cutefish::ui::Menu> m_branchPickerMenu;
    std::unique_ptr<cutefish::ui::AboutDialog> m_about;
    std::unique_ptr<cutefish::ui::ConfirmDialog> m_discardDialog;
    std::unique_ptr<cutefish::ui::ConfirmDialog> m_removeDialog;
    std::unique_ptr<cutefish::ui::FileChooser> m_openChooser;
    std::unique_ptr<BranchDialog> m_branchDialog;
    std::unique_ptr<CloneDialog> m_cloneDialog;
    std::unique_ptr<NewRepositoryDialog> m_newRepositoryDialog;
    std::unique_ptr<PreferencesDialog> m_preferencesDialog;
    std::unique_ptr<RemoteDialog> m_remoteDialog;
    std::unique_ptr<GitHubAccountDialog> m_gitHubAccountDialog;
    std::unique_ptr<GitHubRepositoriesDialog> m_gitHubRepositoriesDialog;

    WelcomeView* m_welcome = nullptr;
    RepositoryView* m_repositoryView = nullptr;
    GitHubPanel* m_gitHubPanel = nullptr;
    std::string m_shownRepoPath;
    bool m_cloneInProgress = false;

    size_t m_fetchItem = 0;
    size_t m_pullItem = 0;
    size_t m_pushItem = 0;
    size_t m_refreshItem = 0;
    size_t m_remoteItem = 0;
    size_t m_showInFolderItem = 0;
    size_t m_removeItem = 0;
    size_t m_newBranchItem = 0;
    size_t m_changesItem = 0;
    size_t m_historyItem = 0;
};

} // namespace cutegit
