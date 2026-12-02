// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <memory>
#include <string>

#include "config.h"
#include "github/githubclient.h"
#include "ui/dialog_window.h"

namespace cutefish::ui {
class BusyIndicator;
class CheckBox;
class Column;
class ColumnLayout;
class ComboBox;
class DialogButton;
class FileChooser;
class Label;
class ScrollView;
class SearchField;
class TextField;
class Window;
}

namespace cutegit {

// A small form in the toolkit's dialog shell. Every dialog closes on its
// Cancel button or window close and leaves its result to a callback.
class BranchDialog
{
public:
    BranchDialog(cutefish::ui::Window* parent, std::string currentBranch);
    ~BranchDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }

    std::function<void(std::string name)> onAccepted;

private:
    void accept();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::TextField* m_name;
    cutefish::ui::Label* m_error;
    cutefish::ui::DialogButton* m_create;
    bool m_open = false;
};

class NewRepositoryDialog
{
public:
    NewRepositoryDialog(cutefish::ui::Window* parent, std::string defaultLocation);
    ~NewRepositoryDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }

    std::function<void(std::string parent, std::string name)> onAccepted;

private:
    void accept();
    void chooseFolder();
    void updatePreview();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::TextField* m_name;
    cutefish::ui::TextField* m_location;
    cutefish::ui::Label* m_preview;
    cutefish::ui::Label* m_error;
    cutefish::ui::DialogButton* m_create;
    std::unique_ptr<cutefish::ui::FileChooser> m_chooser;
    std::string m_defaultLocation;
    bool m_open = false;
};

class CloneDialog
{
public:
    CloneDialog(cutefish::ui::Window* parent, std::string defaultLocation);
    ~CloneDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }

    void setSource(std::string url, std::string path);
    void setBusy(bool busy);
    void setProgress(std::string message);
    void setError(std::string message);

    std::function<void(std::string url, std::string path)> onCloneRequested;

private:
    void accept();
    void chooseFolder();
    void updateSuggestedPath();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::TextField* m_url;
    cutefish::ui::TextField* m_path;
    cutefish::ui::DialogButton* m_browse;
    cutefish::ui::DialogButton* m_cancel;
    cutefish::ui::DialogButton* m_clone;
    cutefish::ui::Label* m_status;
    cutefish::ui::BusyIndicator* m_busy;
    std::unique_ptr<cutefish::ui::FileChooser> m_chooser;
    std::string m_defaultLocation;
    bool m_pathEdited = false;
    bool m_open = false;
};

class PreferencesDialog
{
public:
    PreferencesDialog(cutefish::ui::Window* parent, Preferences preferences);
    ~PreferencesDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }

    std::function<void(Preferences preferences)> onSave;

private:
    void accept();
    void chooseFolder();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::TextField* m_name;
    cutefish::ui::TextField* m_email;
    cutefish::ui::TextField* m_clonePath;
    cutefish::ui::CheckBox* m_openLast;
    cutefish::ui::DialogButton* m_save;
    std::unique_ptr<cutefish::ui::FileChooser> m_chooser;
    Preferences m_preferences;
    bool m_open = false;
};

// Add, choose and remove GitHub accounts. Connecting adds a token; it is
// validated by AppWindow before the dialog closes.
class RemoteDialog
{
public:
    RemoteDialog(cutefish::ui::Window* parent, std::string repository, std::string currentUrl,
                 std::string suggestedUrl);
    ~RemoteDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }
    void setBusy(bool busy);
    void setError(std::string message);

    std::function<void(std::string url)> onSave;

private:
    void accept();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::TextField* m_url;
    cutefish::ui::Label* m_status;
    cutefish::ui::DialogButton* m_save;
    bool m_busy = false;
    bool m_open = false;
};

class GitHubAccountDialog
{
public:
    GitHubAccountDialog(cutefish::ui::Window* parent, std::vector<GitHubAccount> accounts,
                        std::string activeLogin);
    ~GitHubAccountDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }
    void setBusy(bool busy);
    void setError(std::string message);
    void setAccounts(std::vector<GitHubAccount> accounts, std::string activeLogin);

    std::function<void(std::string token)> onConnect;
    std::function<void(std::string login)> onActivate;
    std::function<void(std::string login)> onRemove;
    std::function<void()> onOpenTokenPage;

private:
    void accept();
    void selectedAccountActivated();
    void updateTokenState();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::Column* m_accountGroup;
    cutefish::ui::ComboBox* m_accountChoice;
    cutefish::ui::DialogButton* m_remove;
    cutefish::ui::TextField* m_token;
    cutefish::ui::DialogButton* m_paste;
    cutefish::ui::DialogButton* m_show;
    cutefish::ui::Label* m_status;
    cutefish::ui::DialogButton* m_connect;
    std::vector<GitHubAccount> m_accounts;
    std::string m_activeLogin;
    bool m_busy = false;
    bool m_open = false;
    bool m_showToken = false;
};

// The repositories of the active GitHub account, searchable, with a clone
// for the chosen one.
class GitHubRepositoriesDialog
{
public:
    GitHubRepositoriesDialog(cutefish::ui::Window* parent, std::string login);
    ~GitHubRepositoriesDialog();

    void show();
    void close();
    bool isOpen() const { return m_open; }
    void setBusy(bool busy);
    void setError(std::string message);
    void setRepositories(std::vector<GitHubRepository> repositories);

    std::function<void(const GitHubRepository& repository)> onCloneRequested;
    std::function<void()> onRefreshRequested;

private:
    class RepositoryRow;
    void filter();
    void select(int index);
    void cloneSelected();

    cutefish::ui::DialogWindow m_dialog;
    cutefish::ui::SearchField* m_search;
    cutefish::ui::ScrollView* m_scroll;
    cutefish::ui::ColumnLayout* m_list;
    cutefish::ui::Label* m_status;
    cutefish::ui::BusyIndicator* m_busy;
    cutefish::ui::DialogButton* m_refresh;
    cutefish::ui::DialogButton* m_clone;
    std::vector<GitHubRepository> m_repositories;
    std::vector<GitHubRepository> m_filtered;
    std::vector<RepositoryRow*> m_rows;
    std::string m_login;
    int m_selected = -1;
    bool m_loading = false;
    bool m_open = false;
};

} // namespace cutegit
