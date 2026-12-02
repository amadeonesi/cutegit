// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <string>
#include <vector>

namespace cutegit {

struct GitHubAccount
{
    std::string login;
    std::string name;
    std::string email;
    std::string token;
};

struct Preferences
{
    std::string authorName;
    std::string authorEmail;
    std::string clonePath;
    bool openLastRepository = true;
};

std::string configPath();

std::vector<std::string> recentRepositories();
std::string lastRepository();
void rememberRepository(const std::string& path);
void forgetRepository(const std::string& path);

Preferences loadPreferences();
void savePreferences(const Preferences& preferences);

std::vector<GitHubAccount> loadGitHubAccounts();
void saveGitHubAccounts(const std::vector<GitHubAccount>& accounts);
std::string activeGitHubLogin();
void setActiveGitHubLogin(const std::string& login);

} // namespace cutegit
