// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "github/githubclient.h"

#include <charconv>
#include <string_view>
#include <utility>

#include "base/json.h"
#include "base/strings.h"
#include "git/commandrunner.h"

using cutefish::base::json::Value;
using cutefish::base::strings::trimmed;

namespace cutegit {

namespace {

std::string curlConfig(const std::string& path, const std::string& token)
{
    std::string config;
    config += "header = \"Accept: application/vnd.github+json\"\n";
    config += "header = \"X-GitHub-Api-Version: 2022-11-28\"\n";
    config += "header = \"Authorization: Bearer " + token + "\"\n";
    config += "url = \"https://api.github.com" + path + "\"\n";
    return config;
}

std::string apiError(std::string_view body, int status)
{
    const std::optional<Value> root = Value::parse(body);
    if (root && root->isObject()) {
        const std::string message = (*root)["message"].toString();
        if (!message.empty())
            return "GitHub returned " + std::to_string(status) + ": " + message;
    }
    return "GitHub returned HTTP " + std::to_string(status) + ".";
}

bool splitHttpResponse(const std::string& response, std::string& body, int& status)
{
    const size_t newline = response.rfind('\n');
    if (newline == std::string::npos)
        return false;
    const std::string_view code = trimmed(std::string_view(response).substr(newline + 1));
    const auto [end, error] = std::from_chars(code.data(), code.data() + code.size(), status);
    if (error != std::errc() || end != code.data() + code.size())
        return false;
    body = response.substr(0, newline);
    return true;
}

std::string stringMember(const Value& object, std::string_view name)
{
    return object[name].toString();
}

} // namespace

GitHubClient::GitHubClient(CommandRunner* runner)
    : m_runner(runner)
{
}

void GitHubClient::get(std::string path, std::string token, JsonCallback done)
{
    if (!m_runner) {
        if (done)
            done(false, "The GitHub client is not ready.", {});
        return;
    }
    if (token.empty()) {
        if (done)
            done(false, "Add a GitHub token first.", {});
        return;
    }

    std::string stdin = curlConfig(path, token);
    m_runner->run("curl",
                  {"-sS", "--max-time", "30", "--write-out", "\n%{http_code}", "--config", "-"},
                  {}, {}, [done = std::move(done)](CommandResult result) {
                      if (!result.ok()) {
                          if (done) {
                              std::string error(trimmed(result.error));
                              if (error.empty())
                                  error = "Could not reach GitHub.";
                              done(false, std::move(error), {});
                          }
                          return;
                      }
                      std::string body;
                      int status = 0;
                      if (!splitHttpResponse(result.output, body, status)) {
                          if (done)
                              done(false, "GitHub returned an unexpected response.", {});
                          return;
                      }
                      if (status < 200 || status >= 300) {
                          if (done)
                              done(false, apiError(body, status), {});
                          return;
                      }
                      if (done)
                          done(true, {}, std::move(body));
                  },
                  {}, {}, std::move(stdin));
}

void GitHubClient::fetchUser(std::string token, UserCallback done)
{
    get("/user", std::move(token), [done = std::move(done)](bool success, std::string error, std::string json) {
        if (!success) {
            if (done)
                done(false, std::move(error), {});
            return;
        }
        const std::optional<Value> root = Value::parse(json);
        if (!root || !root->isObject()) {
            if (done)
                done(false, "GitHub returned an unexpected account response.", {});
            return;
        }
        GitHubAccount account;
        account.login = stringMember(*root, "login");
        account.name = stringMember(*root, "name");
        account.email = stringMember(*root, "email");
        if (account.login.empty()) {
            if (done)
                done(false, "GitHub did not return a login name for this token.", {});
            return;
        }
        if (account.name.empty())
            account.name = account.login;
        if (done)
            done(true, {}, std::move(account));
    });
}

void GitHubClient::fetchRepositories(const GitHubAccount& account, RepositoriesCallback done)
{
    constexpr const char* kPath =
            "/user/repos?per_page=100&sort=updated&affiliation=owner,collaborator,organization_member";
    get(kPath, account.token, [done = std::move(done)](bool success, std::string error, std::string json) {
        if (!success) {
            if (done)
                done(false, std::move(error), {});
            return;
        }
        const std::optional<Value> root = Value::parse(json);
        if (!root || !root->isArray()) {
            if (done)
                done(false, "GitHub returned an unexpected repository response.", {});
            return;
        }

        std::vector<GitHubRepository> repositories;
        repositories.reserve(root->size());
        for (const Value& item : root->toArray()) {
            if (!item.isObject())
                continue;
            GitHubRepository repository;
            repository.fullName = stringMember(item, "full_name");
            repository.name = stringMember(item, "name");
            repository.description = stringMember(item, "description");
            repository.cloneUrl = stringMember(item, "clone_url");
            repository.sshUrl = stringMember(item, "ssh_url");
            repository.htmlUrl = stringMember(item, "html_url");
            repository.defaultBranch = stringMember(item, "default_branch");
            repository.privateRepository = item["private"].toBool();
            const Value& owner = item["owner"];
            repository.owner = owner.isObject() ? stringMember(owner, "login") : std::string();
            if (!repository.fullName.empty())
                repositories.push_back(std::move(repository));
        }
        if (done)
            done(true, {}, std::move(repositories));
    });
}

} // namespace cutegit
