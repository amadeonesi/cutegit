// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "config.h"

namespace cutegit {

class CommandRunner;

struct GitHubRepository
{
    std::string owner;
    std::string name;
    std::string fullName;
    std::string description;
    std::string cloneUrl;
    std::string sshUrl;
    std::string htmlUrl;
    std::string defaultBranch;
    bool privateRepository = false;
};

// GitHub's REST API, used for the account and repository setup. Requests go
// through curl with the token on standard input, never in an argument list.
class GitHubClient
{
public:
    using UserCallback = std::function<void(bool success, std::string error, GitHubAccount account)>;
    using RepositoriesCallback = std::function<void(bool success, std::string error,
                                                    std::vector<GitHubRepository> repositories)>;

    explicit GitHubClient(CommandRunner* runner);

    void fetchUser(std::string token, UserCallback done);
    void fetchRepositories(const GitHubAccount& account, RepositoriesCallback done);

private:
    using JsonCallback = std::function<void(bool success, std::string error, std::string json)>;
    void get(std::string path, std::string token, JsonCallback done);

    CommandRunner* m_runner;
};

} // namespace cutegit
