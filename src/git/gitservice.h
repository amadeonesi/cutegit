// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "git/commandrunner.h"

namespace cutegit {

struct Change
{
    std::string path;
    std::string oldPath;
    char index = ' ';
    char worktree = ' ';

    bool untracked() const { return index == '?' && worktree == '?'; }
    bool staged() const { return index != ' ' && index != '?'; }
    bool unstaged() const { return worktree != ' '; }
    bool fullyStaged() const { return staged() && !unstaged(); }
    char status() const;
};

struct Branch
{
    std::string name;
    std::string upstream;
    bool current = false;
};

struct Commit
{
    std::string hash;
    std::string shortHash;
    std::string author;
    std::string email;
    std::string date;
    std::string subject;
};

struct RepositoryState
{
    std::string path;
    std::string name;
    std::string headBranch;
    std::string upstream;
    std::string remoteUrl;
    std::string authorName;
    std::string authorEmail;
    std::vector<Change> changes;
    std::vector<Branch> branches;
    std::vector<Commit> commits;
    int ahead = 0;
    int behind = 0;
    bool hasHead = false;
    bool valid = false;
    bool loading = false;
    bool busy = false;

    size_t stagedCount() const;
    size_t unstagedCount() const;
};

struct GitDiff
{
    std::string text;
    std::string error;
    int additions = 0;
    int deletions = 0;
    bool binary = false;
};

// All of CuteGit's Git work. Commands run asynchronously; a refresh asks for
// status, branches, history, remotes and identity at once and publishes one
// consistent snapshot when the last answer arrives.
class GitService
{
public:
    using Completion = std::function<void(bool success, std::string message)>;
    using DiffCallback = std::function<void(GitDiff)>;

    explicit GitService(CommandRunner* runner);

    void openRepository(const std::string& path, Completion done = {});
    void closeRepository();
    bool isOpen() const { return m_state.valid; }
    const RepositoryState& state() const { return m_state; }

    void refresh();
    void setGitHubToken(std::string login, std::string token);

    void toggleStaged(const Change& change);
    void stageAll();
    void unstageAll();
    void discardChange(const Change& change);
    void commit(std::string summary, std::string description, Completion done = {});
    void fetch();
    void pull();
    void push();
    void checkoutBranch(std::string branch);
    void createBranch(std::string branch);
    void setRemote(std::string url, Completion done = {});

    void loadWorkingDiff(const Change& change, DiffCallback done);
    void loadCommitDiff(const Commit& commit, DiffCallback done);

    void cloneRepository(std::string url, std::string path, std::function<void(std::string)> progress,
                         Completion done);
    void createRepository(std::string parent, std::string name, Completion done);

    std::function<void()> onChanged;
    std::function<void(std::string message, bool error)> onNotice;

private:
    static const std::vector<std::string>& gitEnvironment();
    void notify();
    void startRefresh();
    bool canAct() const;
    void setBusy(bool busy);
    void runAction(std::vector<std::string> arguments, std::string successMessage, Completion done = {},
                   bool refreshAfter = true, std::vector<std::string> environment = {});
    void runGit(std::vector<std::string> arguments, CommandRunner::Callback done);
    std::string commandError(const CommandResult& result) const;
    std::vector<std::string> gitEnvironmentFor(const std::string& url) const;

    CommandRunner* m_runner;
    std::string m_gitHubLogin;
    std::string m_gitHubToken;
    RepositoryState m_state;
    uint64_t m_generation = 0;
    size_t m_pending = 0;
    std::string m_refreshHeadBranch;
};

std::string trimText(std::string_view text);
std::string repositoryNameFromPath(const std::string& path);
std::string lastProgressLine(std::string_view text);
std::string normalizeCloneUrl(std::string url);

} // namespace cutegit
