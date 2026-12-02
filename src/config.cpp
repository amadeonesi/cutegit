// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "config.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <utility>

#include "base/json.h"
#include "base/paths.h"
#include "base/settings.h"

namespace cutegit {

namespace {

constexpr const char* kRecentKey = "Repositories/recent";
constexpr const char* kLastKey = "Repositories/last";
constexpr const char* kOpenLastKey = "Preferences/openLastRepository";
constexpr const char* kClonePathKey = "Preferences/clonePath";
constexpr const char* kAuthorNameKey = "Preferences/authorName";
constexpr const char* kAuthorEmailKey = "Preferences/authorEmail";
constexpr const char* kActiveGitHubKey = "GitHub/activeAccount";
constexpr size_t kMaximumRecent = 10;

std::string defaultClonePath()
{
    return (std::filesystem::path(cutefish::base::paths::userDirectory(
                     cutefish::base::paths::UserDirectory::Documents))
            / "GitHub")
            .string();
}

} // namespace

std::string configPath()
{
    return cutefish::base::paths::cutefishConfig("cutegit");
}

namespace {

std::string gitHubAccountsPath()
{
    return (std::filesystem::path(configPath()).parent_path() / "cutegit-github.json").string();
}

} // namespace

std::vector<std::string> recentRepositories()
{
    cutefish::base::Settings settings(configPath());
    std::vector<std::string> repositories = settings.stringListValue(kRecentKey);
    repositories.erase(std::remove(repositories.begin(), repositories.end(), std::string()), repositories.end());
    return repositories;
}

std::string lastRepository()
{
    cutefish::base::Settings settings(configPath());
    const std::string last = settings.stringValue(kLastKey);
    if (!last.empty())
        return last;
    const std::vector<std::string> recent = recentRepositories();
    return recent.empty() ? std::string() : recent.front();
}

void rememberRepository(const std::string& path)
{
    if (path.empty())
        return;
    cutefish::base::Settings settings(configPath());
    std::vector<std::string> repositories = settings.stringListValue(kRecentKey);
    repositories.erase(std::remove(repositories.begin(), repositories.end(), path), repositories.end());
    repositories.insert(repositories.begin(), path);
    if (repositories.size() > kMaximumRecent)
        repositories.resize(kMaximumRecent);
    settings.setValue(kRecentKey, repositories);
    settings.setValue(kLastKey, path);
}

void forgetRepository(const std::string& path)
{
    cutefish::base::Settings settings(configPath());
    std::vector<std::string> repositories = settings.stringListValue(kRecentKey);
    repositories.erase(std::remove(repositories.begin(), repositories.end(), path), repositories.end());
    settings.setValue(kRecentKey, repositories);
    if (settings.stringValue(kLastKey) == path)
        settings.setValue(kLastKey, repositories.empty() ? std::string() : repositories.front());
}

Preferences loadPreferences()
{
    cutefish::base::Settings settings(configPath());
    Preferences preferences;
    preferences.authorName = settings.stringValue(kAuthorNameKey);
    preferences.authorEmail = settings.stringValue(kAuthorEmailKey);
    preferences.clonePath = settings.stringValue(kClonePathKey, defaultClonePath());
    if (preferences.clonePath.empty())
        preferences.clonePath = defaultClonePath();
    preferences.openLastRepository = settings.boolValue(kOpenLastKey, true);
    return preferences;
}

void savePreferences(const Preferences& preferences)
{
    cutefish::base::Settings settings(configPath());
    settings.setValue(kAuthorNameKey, preferences.authorName);
    settings.setValue(kAuthorEmailKey, preferences.authorEmail);
    settings.setValue(kClonePathKey, preferences.clonePath);
    settings.setValue(kOpenLastKey, preferences.openLastRepository);
}

std::vector<GitHubAccount> loadGitHubAccounts()
{
    std::ifstream stream(gitHubAccountsPath(), std::ios::binary);
    if (!stream)
        return {};
    std::ostringstream contents;
    contents << stream.rdbuf();
    const std::optional<cutefish::base::json::Value> root =
            cutefish::base::json::Value::parse(contents.str());
    if (!root || !root->isArray())
        return {};

    std::vector<GitHubAccount> accounts;
    for (const cutefish::base::json::Value& entry : root->toArray()) {
        if (!entry.isObject())
            continue;
        GitHubAccount account;
        account.login = entry["login"].toString();
        account.name = entry["name"].toString();
        account.email = entry["email"].toString();
        account.token = entry["token"].toString();
        if (!account.login.empty() && !account.token.empty())
            accounts.push_back(std::move(account));
    }
    return accounts;
}

void saveGitHubAccounts(const std::vector<GitHubAccount>& accounts)
{
    cutefish::base::json::Value::Array array;
    for (const GitHubAccount& account : accounts) {
        cutefish::base::json::Value::Object object;
        object.emplace_back("login", account.login);
        object.emplace_back("name", account.name);
        object.emplace_back("email", account.email);
        object.emplace_back("token", account.token);
        array.push_back(cutefish::base::json::Value::object(std::move(object)));
    }

    const std::string path = gitHubAccountsPath();
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), error);
    const std::string temporary = path + ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream)
            return;
        stream << cutefish::base::json::Value(std::move(array)).serialize(true);
    }
    ::chmod(temporary.c_str(), 0600);
    std::filesystem::rename(temporary, path, error);
    ::chmod(path.c_str(), 0600);
}

std::string activeGitHubLogin()
{
    cutefish::base::Settings settings(configPath());
    return settings.stringValue(kActiveGitHubKey);
}

void setActiveGitHubLogin(const std::string& login)
{
    cutefish::base::Settings settings(configPath());
    settings.setValue(kActiveGitHubKey, login);
}

} // namespace cutegit
