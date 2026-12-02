// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "dialogs/dialogs.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <string_view>
#include <utility>

#include "base/i18n.h"
#include "base/strings.h"
#include "ui/cell_layout.h"
#include "ui/check_box.h"
#include "ui/clipboard.h"
#include "ui/color_provider.h"
#include "ui/combo_box.h"
#include "ui/dialog_window.h"
#include "ui/icon.h"
#include "ui/painter.h"
#include "ui/file_chooser.h"
#include "ui/keys.h"
#include "ui/label.h"
#include "ui/layout.h"
#include "ui/progress_bar.h"
#include "ui/search_field.h"
#include "ui/scroll_view.h"
#include "ui/text_field.h"
#include "ui/theme.h"
#include "ui/window.h"
#include "widgets/colors.h"
#include "widgets/metrics.h"

using namespace cutefish::ui;
using cutefish::i18n::tr;

namespace cutegit {

namespace {

std::string trimText(std::string_view text)
{
    return std::string(cutefish::base::strings::trimmed(text));
}

std::string extractGitHubToken(std::string text)
{
    static constexpr std::string_view prefixes[] = {"ghp_", "github_pat_", "gho_", "ghu_", "ghs_", "ghr_"};
    for (std::string_view prefix : prefixes) {
        const size_t start = text.find(prefix);
        if (start == std::string::npos)
            continue;
        size_t end = start;
        while (end < text.size()) {
            const unsigned char c = static_cast<unsigned char>(text[end]);
            if (!std::isalnum(c) && c != '_')
                break;
            ++end;
        }
        return text.substr(start, end - start);
    }
    return {};
}

Label* addDescription(Column* column, std::string text)
{
    Label* label = column->addChild<Label>(std::move(text));
    label->setFontSize(12);
    label->setColor(ColorId::DisabledText);
    label->setWrap(true);
    label->setLayoutHints({.fillWidth = true});
    return label;
}

Column* addGroup(Column* column, std::string label, TextField*& field)
{
    Column* group = column->addChild<Column>();
    group->setSpacing(6);
    group->setLayoutHints({.fillWidth = true});
    Label* caption = group->addChild<Label>(std::move(label));
    caption->setFontSize(11);
    caption->setWeight(500);
    caption->setColor(withAlpha(ColorId::Text, 0.75));
    field = group->addChild<TextField>();
    field->setLayoutHints({.fillWidth = true});
    return group;
}

Label* addStatus(Column* column)
{
    Label* status = column->addChild<Label>();
    status->setFontSize(metrics::footnote);
    status->setColor(ColorId::DisabledText);
    status->setElide(Label::Elide::Middle);
    status->setLayoutHints({.fillWidth = true, .preferredHeight = 18});
    return status;
}

Row* addActions(Column* column, DialogButton*& cancel, DialogButton*& primary, std::string primaryText)
{
    Row* actions = column->addChild<Row>();
    actions->setSpacing(8);
    actions->setLayoutHints({.fillWidth = true});
    actions->addStretch();
    cancel = actions->addChild<DialogButton>(tr("Cancel"));
    primary = actions->addChild<DialogButton>(std::move(primaryText), true);
    return actions;
}

std::string suggestedRepositoryName(const std::string& url)
{
    std::string text = trimText(url);
    while (!text.empty() && text.back() == '/')
        text.pop_back();
    if (text.empty())
        return {};
    if (text.ends_with(".git"))
        text.resize(text.size() - 4);
    const size_t slash = text.find_last_of("/:");
    if (slash != std::string::npos)
        text = text.substr(slash + 1);
    return text;
}

std::string pathFor(const std::string& parent, const std::string& name)
{
    if (parent.empty())
        return name;
    return (std::filesystem::path(parent) / name).string();
}

} // namespace

BranchDialog::BranchDialog(Window* parent, std::string currentBranch)
    : m_dialog(parent, tr("New Branch"), 420)
{
    auto content = std::make_unique<Column>();
    content->setSpacing(12);
    if (currentBranch.empty())
        addDescription(content.get(), tr("Create a new branch at the current commit."));
    else
        addDescription(content.get(), tr("Create a new branch from ") + currentBranch + ".");
    TextField* field = nullptr;
    addGroup(content.get(), tr("Branch name"), field);
    m_name = field;
    m_name->setPlaceholder(tr("feature/my-work"));
    m_error = addStatus(content.get());
    DialogButton* cancel = nullptr;
    addActions(content.get(), cancel, m_create, tr("Create Branch"));
    m_dialog.setContentView(std::move(content));

    cancel->onClicked = [this] { close(); };
    m_create->onClicked = [this] { accept(); };
    m_name->onAccepted = [this] { accept(); };
    m_error->setVisible(false);
    m_dialog.onClosed = [this] { m_open = false; };
}

BranchDialog::~BranchDialog() = default;

void BranchDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_name->setFocus(FocusReason::Keyboard);
}

void BranchDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void BranchDialog::accept()
{
    const std::string name = trimText(m_name->text());
    if (name.empty()) {
        m_error->setText(tr("Enter a branch name."));
        m_error->setColor(ColorId::DestructiveAction);
        m_error->setVisible(true);
        return;
    }
    if (name.front() == '-' || name.find_first_of(" \t\n") != std::string::npos) {
        m_error->setText(tr("Enter a valid branch name."));
        m_error->setColor(ColorId::DestructiveAction);
        m_error->setVisible(true);
        return;
    }
    close();
    if (onAccepted)
        onAccepted(name);
}

NewRepositoryDialog::NewRepositoryDialog(Window* parent, std::string defaultLocation)
    : m_dialog(parent, tr("Create New Repository"), 500)
    , m_defaultLocation(std::move(defaultLocation))
{
    auto content = std::make_unique<Column>();
    content->setSpacing(12);
    addDescription(content.get(), tr("Start a Git repository in a new folder."));

    TextField* name = nullptr;
    addGroup(content.get(), tr("Repository name"), name);
    m_name = name;
    m_name->setPlaceholder(tr("my-project"));

    Column* locationGroup = content->addChild<Column>();
    locationGroup->setSpacing(6);
    locationGroup->setLayoutHints({.fillWidth = true});
    Label* locationLabel = locationGroup->addChild<Label>(tr("Location"));
    locationLabel->setFontSize(11);
    locationLabel->setWeight(500);
    locationLabel->setColor(withAlpha(ColorId::Text, 0.75));
    Row* locationRow = locationGroup->addChild<Row>();
    locationRow->setSpacing(8);
    locationRow->setLayoutHints({.fillWidth = true});
    m_location = locationRow->addChild<TextField>(m_defaultLocation);
    m_location->setLayoutHints({.fillWidth = true});
    DialogButton* browse = locationRow->addChild<DialogButton>(tr("Browse..."));
    browse->onClicked = [this] { chooseFolder(); };

    m_preview = addStatus(content.get());
    m_error = addStatus(content.get());
    m_error->setVisible(false);
    DialogButton* cancel = nullptr;
    addActions(content.get(), cancel, m_create, tr("Create Repository"));
    m_dialog.setContentView(std::move(content));

    cancel->onClicked = [this] { close(); };
    m_create->onClicked = [this] { accept(); };
    m_name->onAccepted = [this] { accept(); };
    m_location->onAccepted = [this] { accept(); };
    m_name->onTextChanged = [this] { updatePreview(); };
    m_location->onTextChanged = [this] { updatePreview(); };
    updatePreview();
    m_dialog.onClosed = [this] { m_open = false; };
}

NewRepositoryDialog::~NewRepositoryDialog() = default;

void NewRepositoryDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_name->setFocus(FocusReason::Keyboard);
}

void NewRepositoryDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void NewRepositoryDialog::updatePreview()
{
    const std::string name = trimText(m_name->text());
    const std::string location = trimText(m_location->text());
    if (name.empty() || location.empty())
        m_preview->setText(tr("Choose a name and a location."));
    else
        m_preview->setText(tr("Will create ") + pathFor(location, name));
    m_preview->setColor(ColorId::DisabledText);
    m_preview->setToolTip(m_preview->text());
}

void NewRepositoryDialog::chooseFolder()
{
    if (!m_open)
        return;
    m_chooser = std::make_unique<FileChooser>(m_dialog.window());
    m_chooser->setMode(FileChooser::Mode::OpenFolder);
    m_chooser->setTitle(tr("Choose a location"));
    m_chooser->setAcceptLabel(tr("Choose"));
    m_chooser->setCurrentFolder(trimText(m_location->text()));
    m_chooser->onAccepted = [this](const std::vector<std::string>& paths, const std::string&) {
        if (!paths.empty())
            m_location->setText(paths.front());
    };
    m_chooser->open();
}

void NewRepositoryDialog::accept()
{
    const std::string name = trimText(m_name->text());
    const std::string location = trimText(m_location->text());
    if (name.empty()) {
        m_error->setText(tr("Enter a repository name."));
        m_error->setColor(ColorId::DestructiveAction);
        m_error->setVisible(true);
        return;
    }
    if (name == "." || name == ".." || name.find('/') != std::string::npos
        || name.find('\\') != std::string::npos) {
        m_error->setText(tr("Enter a valid folder name."));
        m_error->setColor(ColorId::DestructiveAction);
        m_error->setVisible(true);
        return;
    }
    if (location.empty()) {
        m_error->setText(tr("Choose where to create the repository."));
        m_error->setColor(ColorId::DestructiveAction);
        m_error->setVisible(true);
        return;
    }
    close();
    if (onAccepted)
        onAccepted(location, name);
}

CloneDialog::CloneDialog(Window* parent, std::string defaultLocation)
    : m_dialog(parent, tr("Clone a Repository"), 500)
    , m_defaultLocation(std::move(defaultLocation))
{
    auto content = std::make_unique<Column>();
    content->setSpacing(12);
    addDescription(content.get(), tr("Clone a repository from GitHub or another Git remote."));
    TextField* url = nullptr;
    addGroup(content.get(), tr("Repository URL"), url);
    m_url = url;
    m_url->setPlaceholder(tr("https://github.com/owner/repository.git"));

    Column* pathGroup = content->addChild<Column>();
    pathGroup->setSpacing(6);
    pathGroup->setLayoutHints({.fillWidth = true});
    Label* pathLabel = pathGroup->addChild<Label>(tr("Local path"));
    pathLabel->setFontSize(11);
    pathLabel->setWeight(500);
    pathLabel->setColor(withAlpha(ColorId::Text, 0.75));
    Row* pathRow = pathGroup->addChild<Row>();
    pathRow->setSpacing(8);
    pathRow->setLayoutHints({.fillWidth = true});
    m_path = pathRow->addChild<TextField>(m_defaultLocation);
    m_path->setLayoutHints({.fillWidth = true});
    m_browse = pathRow->addChild<DialogButton>(tr("Browse..."));
    m_browse->onClicked = [this] { chooseFolder(); };

    m_status = addStatus(content.get());
    Row* actions = content->addChild<Row>();
    actions->setSpacing(8);
    actions->setLayoutHints({.fillWidth = true});
    m_busy = actions->addChild<BusyIndicator>();
    m_busy->setRunning(false);
    m_busy->setVisible(false);
    actions->addStretch();
    m_cancel = actions->addChild<DialogButton>(tr("Cancel"));
    m_clone = actions->addChild<DialogButton>(tr("Clone"), true);
    m_dialog.setContentView(std::move(content));

    m_cancel->onClicked = [this] { close(); };
    m_clone->onClicked = [this] { accept(); };
    m_url->onAccepted = [this] { accept(); };
    m_path->onAccepted = [this] { accept(); };
    m_url->onTextChanged = [this] {
        if (!m_pathEdited)
            updateSuggestedPath();
    };
    m_path->onTextEdited = [this] { m_pathEdited = true; };
    m_dialog.onClosed = [this] { m_open = false; };
}

CloneDialog::~CloneDialog() = default;

void CloneDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_url->setFocus(FocusReason::Keyboard);
}

void CloneDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void CloneDialog::setSource(std::string url, std::string path)
{
    m_pathEdited = true;
    m_url->setText(std::move(url));
    m_path->setText(std::move(path));
}

void CloneDialog::updateSuggestedPath()
{
    const std::string name = suggestedRepositoryName(m_url->text());
    m_path->setText(name.empty() ? m_defaultLocation : pathFor(m_defaultLocation, name));
}

void CloneDialog::chooseFolder()
{
    if (!m_open)
        return;
    m_chooser = std::make_unique<FileChooser>(m_dialog.window());
    m_chooser->setMode(FileChooser::Mode::OpenFolder);
    m_chooser->setTitle(tr("Choose where to clone"));
    m_chooser->setAcceptLabel(tr("Choose"));
    m_chooser->setCurrentFolder(trimText(m_path->text()));
    m_chooser->onAccepted = [this](const std::vector<std::string>& paths, const std::string&) {
        if (!paths.empty()) {
            m_pathEdited = true;
            m_path->setText(paths.front());
        }
    };
    m_chooser->open();
}

void CloneDialog::accept()
{
    if (!m_open)
        return;
    const std::string url = trimText(m_url->text());
    const std::string path = trimText(m_path->text());
    if (url.empty()) {
        setError(tr("Enter a repository URL."));
        m_url->setFocus(FocusReason::Keyboard);
        return;
    }
    if (path.empty()) {
        setError(tr("Choose where to clone the repository."));
        m_path->setFocus(FocusReason::Keyboard);
        return;
    }
    setBusy(true);
    if (onCloneRequested)
        onCloneRequested(url, path);
    else
        setError(tr("The repository could not be cloned."));
}

void CloneDialog::setBusy(bool busy)
{
    if (!m_open)
        return;
    m_url->setEnabled(!busy);
    m_path->setEnabled(!busy);
    m_browse->setEnabled(!busy);
    m_cancel->setEnabled(!busy);
    m_clone->setEnabled(!busy);
    m_clone->setText(busy ? tr("Cloning...") : tr("Clone"));
    m_busy->setVisible(busy);
    m_busy->setRunning(busy);
    if (busy) {
        m_status->setText(tr("Cloning repository..."));
        m_status->setColor(ColorId::DisabledText);
    } else {
        m_status->setText({});
    }
}

void CloneDialog::setProgress(std::string message)
{
    if (!m_open)
        return;
    m_status->setText(std::move(message));
    m_status->setColor(ColorId::DisabledText);
    m_status->setToolTip(m_status->text());
}

void CloneDialog::setError(std::string message)
{
    if (!m_open)
        return;
    setBusy(false);
    m_status->setText(std::move(message));
    m_status->setColor(ColorId::DestructiveAction);
    m_status->setToolTip(m_status->text());
}

PreferencesDialog::PreferencesDialog(Window* parent, Preferences preferences)
    : m_dialog(parent, tr("Preferences"), 540)
    , m_preferences(std::move(preferences))
{
    auto content = std::make_unique<Column>();
    content->setSpacing(12);
    addDescription(content.get(), tr("CuteGit uses this identity for commits and stores it in your Git configuration."));

    TextField* name = nullptr;
    addGroup(content.get(), tr("Name"), name);
    m_name = name;
    m_name->setText(m_preferences.authorName);
    m_name->setPlaceholder(tr("Your name"));

    TextField* email = nullptr;
    addGroup(content.get(), tr("Email"), email);
    m_email = email;
    m_email->setText(m_preferences.authorEmail);
    m_email->setPlaceholder(tr("you@example.com"));

    Column* pathGroup = content->addChild<Column>();
    pathGroup->setSpacing(6);
    pathGroup->setLayoutHints({.fillWidth = true});
    Label* pathLabel = pathGroup->addChild<Label>(tr("Default clone location"));
    pathLabel->setFontSize(11);
    pathLabel->setWeight(500);
    pathLabel->setColor(withAlpha(ColorId::Text, 0.75));
    Row* pathRow = pathGroup->addChild<Row>();
    pathRow->setSpacing(8);
    pathRow->setLayoutHints({.fillWidth = true});
    m_clonePath = pathRow->addChild<TextField>(m_preferences.clonePath);
    m_clonePath->setLayoutHints({.fillWidth = true});
    DialogButton* browse = pathRow->addChild<DialogButton>(tr("Browse..."));
    browse->onClicked = [this] { chooseFolder(); };

    m_openLast = content->addChild<CheckBox>(tr("Open the most recent repository at launch"));
    m_openLast->setChecked(m_preferences.openLastRepository);
    m_openLast->setLayoutHints({.fillWidth = true});

    DialogButton* cancel = nullptr;
    addActions(content.get(), cancel, m_save, tr("Save"));
    m_dialog.setContentView(std::move(content));

    cancel->onClicked = [this] { close(); };
    m_save->onClicked = [this] { accept(); };
    m_name->onAccepted = [this] { accept(); };
    m_email->onAccepted = [this] { accept(); };
    m_clonePath->onAccepted = [this] { accept(); };
    m_dialog.onClosed = [this] { m_open = false; };
}

PreferencesDialog::~PreferencesDialog() = default;

void PreferencesDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_name->setFocus(FocusReason::Keyboard);
}

void PreferencesDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void PreferencesDialog::chooseFolder()
{
    if (!m_open)
        return;
    m_chooser = std::make_unique<FileChooser>(m_dialog.window());
    m_chooser->setMode(FileChooser::Mode::OpenFolder);
    m_chooser->setTitle(tr("Choose the default clone location"));
    m_chooser->setAcceptLabel(tr("Choose"));
    m_chooser->setCurrentFolder(trimText(m_clonePath->text()));
    m_chooser->onAccepted = [this](const std::vector<std::string>& paths, const std::string&) {
        if (!paths.empty())
            m_clonePath->setText(paths.front());
    };
    m_chooser->open();
}

void PreferencesDialog::accept()
{
    Preferences preferences = m_preferences;
    preferences.authorName = trimText(m_name->text());
    preferences.authorEmail = trimText(m_email->text());
    preferences.clonePath = trimText(m_clonePath->text());
    preferences.openLastRepository = m_openLast->isChecked();
    close();
    if (onSave)
        onSave(std::move(preferences));
}


GitHubAccountDialog::GitHubAccountDialog(Window* parent, std::vector<GitHubAccount> accounts,
                                         std::string activeLogin)
    : m_dialog(parent, tr("GitHub Accounts"), 540)
    , m_accounts(std::move(accounts))
    , m_activeLogin(std::move(activeLogin))
{
    auto content = std::make_unique<Column>();
    content->setSpacing(12);
    addDescription(content.get(),
                   tr("Connect GitHub to list your repositories and clone them. CuteGit stores the token "
                      "in a private user file and never puts it in a command line."));

    m_accountGroup = content->addChild<Column>();
    m_accountGroup->setSpacing(6);
    m_accountGroup->setLayoutHints({.fillWidth = true});
    Label* accountsLabel = m_accountGroup->addChild<Label>(tr("Accounts"));
    accountsLabel->setFontSize(11);
    accountsLabel->setWeight(500);
    accountsLabel->setColor(withAlpha(ColorId::Text, 0.75));
    Row* accountsRow = m_accountGroup->addChild<Row>();
    accountsRow->setSpacing(8);
    accountsRow->setLayoutHints({.fillWidth = true});
    m_accountChoice = accountsRow->addChild<ComboBox>();
    m_accountChoice->setLayoutHints({.fillWidth = true});
    m_accountChoice->onActivated = [this](int) { selectedAccountActivated(); };
    m_remove = accountsRow->addChild<DialogButton>(tr("Remove"));
    m_remove->onClicked = [this] {
        const int index = m_accountChoice->currentIndex();
        if (index >= 0 && index < int(m_accounts.size()) && onRemove)
            onRemove(m_accounts[size_t(index)].login);
    };

    Column* tokenGroup = content->addChild<Column>();
    tokenGroup->setSpacing(6);
    tokenGroup->setLayoutHints({.fillWidth = true});
    Label* tokenLabel = tokenGroup->addChild<Label>(tr("Add account with a personal access token"));
    tokenLabel->setFontSize(11);
    tokenLabel->setWeight(500);
    tokenLabel->setColor(withAlpha(ColorId::Text, 0.75));
    Row* tokenRow = tokenGroup->addChild<Row>();
    tokenRow->setSpacing(8);
    tokenRow->setLayoutHints({.fillWidth = true});
    m_token = tokenRow->addChild<TextField>();
    m_token->setLayoutHints({.fillWidth = true});
    m_token->setEchoMode(TextField::EchoMode::Password);
    m_token->setPlaceholder(tr("ghp_... or github_pat_..."));
    m_token->onAccepted = [this] { accept(); };
    m_token->onTextChanged = [this] { updateTokenState(); };
    m_paste = tokenRow->addChild<DialogButton>(tr("Paste"));
    m_show = tokenRow->addChild<DialogButton>(tr("Show"));
    m_paste->onClicked = [this] {
        if (m_busy)
            return;
        m_status->setText(tr("Reading the clipboard..."));
        m_status->setColor(ColorId::DisabledText);
        Clipboard::requestText([this](std::string text) {
            if (!m_open || m_busy)
                return;
            const std::string token = extractGitHubToken(std::move(text));
            if (token.empty()) {
                setError(tr("The clipboard does not contain a GitHub token."));
                return;
            }
            m_token->setText(token);
            m_status->setText(tr("Token pasted. Select Connect to continue."));
            m_status->setColor(ColorId::DisabledText);
            m_token->setFocus(FocusReason::Keyboard);
        });
    };
    m_show->onClicked = [this] {
        m_showToken = !m_showToken;
        m_token->setEchoMode(m_showToken ? TextField::EchoMode::Normal : TextField::EchoMode::Password);
        m_show->setText(m_showToken ? tr("Hide") : tr("Show"));
    };
    DialogButton* tokenPage = content->addChild<DialogButton>(tr("Create a GitHub Token..."));
    tokenPage->onClicked = [this] { if (onOpenTokenPage) onOpenTokenPage(); };

    m_status = addStatus(content.get());
    DialogButton* cancel = nullptr;
    addActions(content.get(), cancel, m_connect, tr("Connect"));
    m_dialog.setContentView(std::move(content));

    cancel->onClicked = [this] { close(); };
    m_connect->onClicked = [this] { accept(); };
    m_dialog.onClosed = [this] { m_open = false; };
    setAccounts(m_accounts, m_activeLogin);
    updateTokenState();
}

GitHubAccountDialog::~GitHubAccountDialog() = default;

void GitHubAccountDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_token->setFocus(FocusReason::Keyboard);
}

void GitHubAccountDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void GitHubAccountDialog::setAccounts(std::vector<GitHubAccount> accounts, std::string activeLogin)
{
    m_accounts = std::move(accounts);
    m_activeLogin = std::move(activeLogin);
    m_accountGroup->setVisible(!m_accounts.empty());
    if (m_accounts.empty())
        return;

    std::vector<std::string> items;
    int active = 0;
    for (size_t i = 0; i < m_accounts.size(); ++i) {
        const GitHubAccount& account = m_accounts[i];
        std::string label = account.login;
        if (!account.name.empty() && account.name != account.login)
            label += "  ·  " + account.name;
        items.push_back(std::move(label));
        if (account.login == m_activeLogin)
            active = int(i);
    }
    m_accountChoice->setItems(std::move(items));
    m_accountChoice->setCurrentIndex(active);
    m_remove->setEnabled(!m_busy);
    updateTokenState();
}

void GitHubAccountDialog::setBusy(bool busy)
{
    m_busy = busy;
    m_token->setEnabled(!busy);
    m_paste->setEnabled(!busy);
    m_show->setEnabled(!busy);
    m_connect->setText(busy ? tr("Connecting...") : tr("Connect"));
    m_accountChoice->setEnabled(!busy);
    m_remove->setEnabled(!busy);
    if (busy)
        m_status->setText(tr("Checking the token with GitHub..."));
    m_status->setColor(ColorId::DisabledText);
    updateTokenState();
}

void GitHubAccountDialog::setError(std::string message)
{
    setBusy(false);
    m_status->setText(std::move(message));
    m_status->setColor(ColorId::DestructiveAction);
    m_status->setToolTip(m_status->text());
}

void GitHubAccountDialog::selectedAccountActivated()
{
    const int index = m_accountChoice->currentIndex();
    if (index < 0 || index >= int(m_accounts.size()))
        return;
    m_activeLogin = m_accounts[size_t(index)].login;
    if (onActivate)
        onActivate(m_activeLogin);
}

void GitHubAccountDialog::updateTokenState()
{
    const bool hasToken = !trimText(m_token->text()).empty();
    m_connect->setEnabled(!m_busy && hasToken);
}

void GitHubAccountDialog::accept()
{
    if (m_busy)
        return;
    std::string token = trimText(m_token->text());
    if (token.empty()) {
        // A paste that has not landed in the field yet can still be picked up
        // from the clipboard; this is also the recovery path if the
        // compositor dropped the field's async paste.
        m_status->setText(tr("Reading the clipboard..."));
        m_status->setColor(ColorId::DisabledText);
        Clipboard::requestText([this](std::string text) {
            if (!m_open || m_busy)
                return;
            std::string token = extractGitHubToken(std::move(text));
            if (token.empty()) {
                setError(tr("The token field is empty. Paste a GitHub personal access token."));
                return;
            }
            m_token->setText(token);
            accept();
        });
        return;
    }
    setBusy(true);
    if (onConnect)
        onConnect(token);
    else
        setError(tr("GitHub is not available."));
}

class GitHubRepositoriesDialog::RepositoryRow : public View
{
public:
    explicit RepositoryRow(GitHubRepository repository)
        : m_repository(std::move(repository))
    {
        setTracksHover(true);
        setLayoutHints({.fillWidth = true});
        m_icon = addChild<Icon>(m_repository.privateRepository ? "lock" : "repository", 16);
        m_icon->setColor(m_repository.privateRepository ? ColorId::DisabledText : ColorId::Highlight);
        m_name = addChild<Label>(m_repository.fullName);
        m_name->setFontSize(12);
        m_name->setWeight(600);
        m_name->setElide(Label::Elide::Middle);
        m_description = addChild<Label>(m_repository.description.empty() ? tr("No description")
                                                                         : m_repository.description);
        m_description->setFontSize(metrics::footnote - 0.5);
        m_description->setColor(ColorId::DisabledText);
        m_description->setElide(Label::Elide::Middle);
        setToolTip(m_repository.description);
    }

    void setSelected(bool selected)
    {
        if (selected == m_selected)
            return;
        m_selected = selected;
        requestPaint();
    }

    void setLast(bool last) { m_last = last; }
    std::function<void()> onClicked;
    bool acceptsPointer() const override { return true; }
    CursorShape cursorShape() const override { return CursorShape::Pointer; }
    SizeF sizeHint() const override { return {0, 58}; }

protected:
    void layout() override
    {
        m_icon->setGeometry({14, 18, 16, 16});
        m_name->setGeometry({40, 8, std::max(0.0, geometry().width - 54), 20});
        m_description->setGeometry({40, 28, std::max(0.0, geometry().width - 54), 19});
    }

    void paint(Painter& painter) override
    {
        if (m_selected)
            painter.fillRect(localRect(), color(CuteColor::FileRowSelected));
        else if (isHovered())
            painter.fillRect(localRect(), color(CuteColor::RowHighlight));
        if (!m_last)
            painter.drawHorizontalLine(40, geometry().height - 1,
                                       std::max(0.0, geometry().width - 54), color(ColorId::Separator));
    }

    void hoverChanged() override { requestPaint(); }

    void pointerPress(const PointerEvent& event) override
    {
        if (event.button == MouseButton::Left)
            m_pressed = true;
        requestPaint();
    }

    void pointerRelease(const PointerEvent& event) override
    {
        if (!m_pressed)
            return;
        m_pressed = false;
        requestPaint();
        if (localRect().contains(event.position) && onClicked)
            onClicked();
    }

private:
    GitHubRepository m_repository;
    Icon* m_icon;
    Label* m_name;
    Label* m_description;
    bool m_selected = false;
    bool m_last = false;
    bool m_pressed = false;
};


RemoteDialog::RemoteDialog(Window* parent, std::string repository, std::string currentUrl,
                           std::string suggestedUrl)
    : m_dialog(parent, tr("Repository Remote"), 540)
{
    auto content = std::make_unique<Column>();
    content->setSpacing(12);
    addDescription(content.get(),
                   tr("CuteGit fetches, pulls and pushes through the remote named origin. "
                      "GitHub HTTPS URLs use the active GitHub account token."));
    Label* repositoryLabel = content->addChild<Label>(repository);
    repositoryLabel->setFontSize(12);
    repositoryLabel->setWeight(600);
    repositoryLabel->setColor(withAlpha(ColorId::Text, 0.75));
    repositoryLabel->setElide(Label::Elide::Middle);

    TextField* url = nullptr;
    addGroup(content.get(), tr("Remote URL"), url);
    m_url = url;
    m_url->setPlaceholder(tr("https://github.com/owner/repository.git"));
    m_url->setText(currentUrl.empty() ? suggestedUrl : currentUrl);
    m_url->onAccepted = [this] { accept(); };

    m_status = addStatus(content.get());
    DialogButton* cancel = nullptr;
    addActions(content.get(), cancel, m_save, tr("Save Remote"));
    m_dialog.setContentView(std::move(content));

    cancel->onClicked = [this] { close(); };
    m_save->onClicked = [this] { accept(); };
    m_dialog.onClosed = [this] { m_open = false; };
}

RemoteDialog::~RemoteDialog() = default;

void RemoteDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_url->setFocus(FocusReason::Keyboard);
}

void RemoteDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void RemoteDialog::setBusy(bool busy)
{
    m_busy = busy;
    m_url->setEnabled(!busy);
    m_save->setEnabled(!busy);
    m_save->setText(busy ? tr("Saving...") : tr("Save Remote"));
    if (busy)
        m_status->setText(tr("Saving the remote..."));
    m_status->setColor(ColorId::DisabledText);
}

void RemoteDialog::setError(std::string message)
{
    setBusy(false);
    m_status->setText(std::move(message));
    m_status->setColor(ColorId::DestructiveAction);
    m_status->setToolTip(m_status->text());
}

void RemoteDialog::accept()
{
    if (m_busy)
        return;
    const std::string url = trimText(m_url->text());
    if (url.empty()) {
        setError(tr("Enter a remote URL."));
        m_url->setFocus(FocusReason::Keyboard);
        return;
    }
    setBusy(true);
    if (onSave)
        onSave(url);
    else
        setError(tr("The remote cannot be saved."));
}

GitHubRepositoriesDialog::GitHubRepositoriesDialog(Window* parent, std::string login)
    : m_dialog(parent, tr("GitHub Repositories"), 620)
    , m_login(std::move(login))
{
    auto content = std::make_unique<Column>();
    content->setSpacing(10);
    addDescription(content.get(), tr("Choose a repository from @") + m_login + " to clone.");

    Row* searchRow = content->addChild<Row>();
    searchRow->setSpacing(8);
    searchRow->setLayoutHints({.fillWidth = true});
    m_search = searchRow->addChild<SearchField>(tr("Find a repository"));
    m_search->setLayoutHints({.fillWidth = true});
    m_refresh = searchRow->addChild<DialogButton>(tr("Refresh"));
    m_refresh->onClicked = [this] { if (onRefreshRequested) onRefreshRequested(); };
    m_search->onTextChanged = [this] { filter(); };

    m_scroll = content->addChild<ScrollView>();
    m_scroll->setScrollDirections(false, true);
    m_scroll->setVerticalBarPadding(4, 4);
    m_scroll->setLayoutHints({.fillWidth = true, .fillHeight = true});
    m_list = m_scroll->setContent<ColumnLayout>();
    m_list->setSpacing(0);
    m_list->setLayoutHints({.fillWidth = true});

    m_status = addStatus(content.get());
    Row* actions = content->addChild<Row>();
    actions->setSpacing(8);
    actions->setLayoutHints({.fillWidth = true});
    m_busy = actions->addChild<BusyIndicator>();
    m_busy->setRunning(false);
    m_busy->setVisible(false);
    actions->addStretch();
    DialogButton* cancel = actions->addChild<DialogButton>(tr("Cancel"));
    m_clone = actions->addChild<DialogButton>(tr("Clone Selected"), true);
    m_dialog.setContentView(std::move(content));
    m_dialog.setHeight(600);

    cancel->onClicked = [this] { close(); };
    m_clone->onClicked = [this] { cloneSelected(); };
    m_search->onAccepted = [this] { cloneSelected(); };
    m_dialog.onClosed = [this] { m_open = false; };
    m_clone->setEnabled(false);
    m_status->setText(tr("Loading repositories..."));
}

GitHubRepositoriesDialog::~GitHubRepositoriesDialog() = default;

void GitHubRepositoriesDialog::show()
{
    m_open = true;
    m_dialog.show();
    m_search->setFocus(FocusReason::Keyboard);
}

void GitHubRepositoriesDialog::close()
{
    if (!m_open)
        return;
    m_open = false;
    m_dialog.close();
}

void GitHubRepositoriesDialog::setBusy(bool busy)
{
    m_loading = busy;
    m_busy->setVisible(busy);
    m_busy->setRunning(busy);
    m_refresh->setEnabled(!busy);
    m_clone->setEnabled(!busy && m_selected >= 0);
    if (busy) {
        m_status->setText(tr("Loading repositories..."));
        m_status->setColor(ColorId::DisabledText);
    }
}

void GitHubRepositoriesDialog::setError(std::string message)
{
    setBusy(false);
    m_status->setText(std::move(message));
    m_status->setColor(ColorId::DestructiveAction);
    m_status->setToolTip(m_status->text());
}

void GitHubRepositoriesDialog::setRepositories(std::vector<GitHubRepository> repositories)
{
    m_repositories = std::move(repositories);
    setBusy(false);
    filter();
}

void GitHubRepositoriesDialog::filter()
{
    if (m_loading)
        return;

    while (!m_list->children().empty())
        m_list->takeChild(m_list->children().front().get());
    m_rows.clear();
    m_filtered.clear();
    m_selected = -1;

    const std::string query = cutefish::base::strings::toAsciiLower(trimText(m_search->text()));
    for (const GitHubRepository& repository : m_repositories) {
        const std::string haystack = cutefish::base::strings::toAsciiLower(
                repository.fullName + " " + repository.description);
        if (query.empty() || haystack.find(query) != std::string::npos)
            m_filtered.push_back(repository);
    }

    for (size_t i = 0; i < m_filtered.size(); ++i) {
        RepositoryRow* row = m_list->addChild<RepositoryRow>(m_filtered[i]);
        row->setLast(i + 1 == m_filtered.size());
        row->onClicked = [this, i] { select(int(i)); };
        m_rows.push_back(row);
    }
    m_list->requestLayout();
    if (!m_filtered.empty())
        select(0);

    if (m_repositories.empty())
        m_status->setText(tr("No repositories were returned for this account."));
    else if (m_filtered.empty())
        m_status->setText(tr("No repositories match this search."));
    else
        m_status->setText(std::to_string(m_filtered.size()) + " " + tr("repositories"));
    m_status->setColor(ColorId::DisabledText);
    m_status->setToolTip(m_status->text());
}

void GitHubRepositoriesDialog::select(int index)
{
    if (index < 0 || index >= int(m_rows.size()))
        return;
    m_selected = index;
    for (size_t i = 0; i < m_rows.size(); ++i)
        m_rows[i]->setSelected(int(i) == index);
    m_clone->setEnabled(!m_loading);
}

void GitHubRepositoriesDialog::cloneSelected()
{
    if (m_selected < 0 || m_selected >= int(m_filtered.size()))
        return;
    GitHubRepository repository = m_filtered[size_t(m_selected)];
    close();
    if (onCloneRequested)
        onCloneRequested(repository);
}


} // namespace cutegit
