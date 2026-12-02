// SPDX-FileCopyrightText: 2026 Amadeo Nesi
// SPDX-License-Identifier: BSD-3-Clause

#include "git/gitservice.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

#include "base/i18n.h"
#include "base/strings.h"

using cutefish::i18n::tr;

namespace cutegit {

namespace {

std::vector<std::string_view> splitNull(std::string_view text)
{
    std::vector<std::string_view> fields;
    size_t start = 0;
    while (start <= text.size()) {
        const size_t end = text.find('\0', start);
        if (end == std::string_view::npos) {
            if (start < text.size())
                fields.push_back(text.substr(start));
            break;
        }
        fields.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return fields;
}

std::vector<std::string_view> splitLines(std::string_view text)
{
    std::vector<std::string_view> lines;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string_view::npos)
            end = text.size();
        std::string_view line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r')
            line.remove_suffix(1);
        lines.push_back(line);
        start = end + 1;
    }
    return lines;
}

std::vector<std::string_view> splitField(std::string_view line, char separator)
{
    std::vector<std::string_view> fields;
    size_t start = 0;
    while (start <= line.size()) {
        const size_t end = line.find(separator, start);
        if (end == std::string_view::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, end - start));
        start = end + 1;
    }
    return fields;
}

void addPaths(std::vector<std::string>& arguments, const Change& change)
{
    arguments.push_back("--");
    arguments.push_back(change.path);
    if (!change.oldPath.empty() && change.oldPath != change.path)
        arguments.push_back(change.oldPath);
}

std::string decodeCountField(std::string_view field)
{
    return std::string(field);
}

void countDiff(const std::string& text, GitDiff& diff)
{
    bool inHunk = false;
    for (std::string_view line : splitLines(text)) {
        if (line.starts_with("@@"))
            inHunk = true;
        if (line.starts_with("Binary files ") || line.starts_with("GIT binary patch")) {
            diff.binary = true;
            continue;
        }
        if (!inHunk)
            continue;
        if (line.starts_with("+++") || line.starts_with("---"))
            continue;
        if (line.starts_with('+'))
            ++diff.additions;
        else if (line.starts_with('-'))
            ++diff.deletions;
    }
}

std::string makeUntrackedDiff(const std::string& repository, const std::string& path, std::string& error,
                              bool& binary)
{
    namespace fs = std::filesystem;
    const fs::path file = fs::path(repository) / path;
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) {
        error = tr("The file cannot be read.");
        return {};
    }
    std::ifstream stream(file, std::ios::binary);
    if (!stream) {
        error = tr("The file cannot be read.");
        return {};
    }
    constexpr size_t kMaximumBytes = 2 * 1024 * 1024;
    std::string contents;
    contents.resize(kMaximumBytes);
    stream.read(contents.data(), std::streamsize(contents.size()));
    const std::streamsize read = stream.gcount();
    contents.resize(size_t(std::max<std::streamsize>(0, read)));
    const bool truncated = stream.peek() != std::char_traits<char>::eof();
    if (contents.find('\0') != std::string::npos) {
        binary = true;
        return {};
    }

    std::vector<std::string_view> lines = splitLines(contents);
    const size_t count = lines.size();
    std::string result = "diff --git a/" + path + " b/" + path + "\nnew file mode 100644\n--- /dev/null\n+++ b/" + path
            + "\n@@ -0,0 +1," + std::to_string(count) + " @@\n";
    for (const std::string_view line : lines) {
        result += '+';
        result += line;
        result += '\n';
    }
    if (truncated)
        result += "\\ No newline at end of file (diff truncated)\n";
    return result;
}

std::string base64(std::string_view input)
{
    static constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string result;
    result.reserve(((input.size() + 2) / 3) * 4);
    size_t i = 0;
    while (i + 2 < input.size()) {
        const uint32_t value = (uint8_t(input[i]) << 16) | (uint8_t(input[i + 1]) << 8) | uint8_t(input[i + 2]);
        result += alphabet[(value >> 18) & 63];
        result += alphabet[(value >> 12) & 63];
        result += alphabet[(value >> 6) & 63];
        result += alphabet[value & 63];
        i += 3;
    }
    if (i < input.size()) {
        uint32_t value = uint32_t(uint8_t(input[i])) << 16;
        result += alphabet[(value >> 18) & 63];
        if (i + 1 < input.size()) {
            value |= uint32_t(uint8_t(input[i + 1])) << 8;
            result += alphabet[(value >> 12) & 63];
            result += alphabet[(value >> 6) & 63];
            result += '=';
        } else {
            result += alphabet[(value >> 12) & 63];
            result += "==";
        }
    }
    return result;
}

std::string parseErrorMessage(const std::string& output, const std::string& error)
{
    const std::string& source = error.empty() ? output : error;
    std::string candidate;
    for (std::string_view line : splitLines(source)) {
        const std::string trimmed = trimText(line);
        if (!trimmed.empty())
            candidate = trimmed;
    }
    if (candidate.empty())
        candidate = trimText(source);
    if (candidate.starts_with("fatal: "))
        candidate.erase(0, 7);
    else if (candidate.starts_with("error: "))
        candidate.erase(0, 7);
    if (candidate.size() > 300)
        candidate = candidate.substr(0, 297) + "...";
    return candidate;
}

} // namespace

std::string trimText(std::string_view text)
{
    const std::string_view trimmed = cutefish::base::strings::trimmed(text);
    return std::string(trimmed);
}

std::string repositoryNameFromPath(const std::string& path)
{
    std::filesystem::path fsPath(path);
    std::string name = fsPath.filename().string();
    if (name.empty())
        name = fsPath.parent_path().filename().string();
    return name.empty() ? tr("Repository") : name;
}

std::string lastProgressLine(std::string_view text)
{
    std::string result;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find_first_of("\r\n", start);
        if (end == std::string_view::npos)
            end = text.size();
        const std::string line = trimText(text.substr(start, end - start));
        if (!line.empty())
            result = line;
        if (end == text.size())
            break;
        start = end + 1;
    }
    if (result.size() > 200)
        result = result.substr(result.size() - 200);
    return result;
}

std::string normalizeCloneUrl(std::string url)
{
    url = trimText(url);
    if (url.empty())
        return {};
    const bool hasScheme = url.find("://") != std::string::npos;
    const bool scpLike = url.find('@') != std::string::npos && !hasScheme;
    if (hasScheme || scpLike || url.starts_with('/') || url.starts_with("file:"))
        return url;
    if (url.starts_with("github.com/"))
        return "https://" + url;
    const size_t slash = url.find('/');
    if (slash != std::string::npos && slash > 0 && slash == url.rfind('/') && url.find(' ') == std::string::npos
        && url.find(':') == std::string::npos)
        return "https://github.com/" + url;
    return url;
}

char Change::status() const
{
    if (untracked())
        return 'A';
    if (index == 'U' || worktree == 'U')
        return '!';
    const char status = worktree != ' ' && worktree != '?' ? worktree : index;
    return status == ' ' ? '?' : status;
}

size_t RepositoryState::stagedCount() const
{
    return size_t(std::count_if(changes.begin(), changes.end(), [](const Change& change) { return change.staged(); }));
}

size_t RepositoryState::unstagedCount() const
{
    return size_t(std::count_if(changes.begin(), changes.end(), [](const Change& change) { return change.unstaged(); }));
}

GitService::GitService(CommandRunner* runner)
    : m_runner(runner)
{
}

const std::vector<std::string>& GitService::gitEnvironment()
{
    static const std::vector<std::string> environment = {
            "GIT_TERMINAL_PROMPT=0",
            "GCM_INTERACTIVE=never",
            "LC_ALL=C",
            "LANG=C",
    };
    return environment;
}

void GitService::notify()
{
    if (onChanged)
        onChanged();
}

bool GitService::canAct() const
{
    return m_state.valid && !m_state.loading && !m_state.busy;
}

void GitService::setBusy(bool busy)
{
    if (m_state.busy == busy)
        return;
    m_state.busy = busy;
    notify();
}

void GitService::openRepository(const std::string& path, Completion done)
{
    if (!m_runner || path.empty()) {
        if (done)
            done(false, tr("Choose a repository folder."));
        return;
    }

    std::error_code ec;
    if (!std::filesystem::exists(path, ec) || !std::filesystem::is_directory(path, ec)) {
        if (done)
            done(false, tr("That folder does not exist."));
        return;
    }

    CommandResult root = m_runner->runSync("git", {"rev-parse", "--show-toplevel"}, path, gitEnvironment(), 6000);
    if (!root.ok()) {
        const std::string message = commandError(root);
        if (done)
            done(false, message.empty() ? tr("That folder is not a Git repository.") : message);
        return;
    }

    std::string repositoryPath = trimText(root.output);
    if (repositoryPath.empty())
        repositoryPath = path;

    ++m_generation;
    m_pending = 0;
    m_state = RepositoryState{};
    m_state.path = repositoryPath;
    m_state.name = repositoryNameFromPath(repositoryPath);
    m_state.valid = true;
    m_state.loading = true;
    startRefresh();
    if (done)
        done(true, {});
}

void GitService::closeRepository()
{
    ++m_generation;
    m_pending = 0;
    m_state = RepositoryState{};
    notify();
}

void GitService::refresh()
{
    if (!m_state.valid)
        return;
    startRefresh();
}

void GitService::setGitHubToken(std::string login, std::string token)
{
    m_gitHubLogin = std::move(login);
    m_gitHubToken = std::move(token);
}

std::vector<std::string> GitService::gitEnvironmentFor(const std::string& url) const
{
    std::vector<std::string> environment = gitEnvironment();
    if (m_gitHubToken.empty() || url.find("github.com") == std::string::npos)
        return environment;
    const std::string credentials = base64((m_gitHubLogin.empty() ? "x-access-token" : m_gitHubLogin) + ":"
                                            + m_gitHubToken);
    // Environment-based Git configuration keeps the token off the command
    // line and out of the repository's config.
    environment.push_back("GIT_CONFIG_COUNT=1");
    environment.push_back("GIT_CONFIG_KEY_0=http.extraHeader");
    environment.push_back("GIT_CONFIG_VALUE_0=Authorization: Basic " + credentials);
    return environment;
}

void GitService::startRefresh()
{
    if (!m_state.valid)
        return;

    const uint64_t generation = ++m_generation;
    m_pending = 7;
    m_refreshHeadBranch.clear();
    m_state.loading = true;
    notify();

    const auto finish = [this, generation] {
        if (generation != m_generation)
            return;
        if (m_pending > 0)
            --m_pending;
        if (m_pending != 0)
            return;

        std::string head = m_refreshHeadBranch;
        if (head.empty()) {
            const auto current = std::find_if(m_state.branches.begin(), m_state.branches.end(),
                                              [](const Branch& branch) { return branch.current; });
            if (current != m_state.branches.end())
                head = current->name;
        }
        m_state.headBranch = head;
        m_state.upstream.clear();
        if (!head.empty()) {
            const auto match = std::find_if(m_state.branches.begin(), m_state.branches.end(),
                                            [&head](const Branch& branch) { return branch.name == head; });
            for (Branch& branch : m_state.branches)
                branch.current = branch.name == head;
            if (match != m_state.branches.end()) {
                m_state.upstream = match->upstream;
            } else {
                Branch missing;
                missing.name = head;
                missing.current = true;
                m_state.branches.insert(m_state.branches.begin(), std::move(missing));
            }
        }

        m_state.loading = false;
        m_state.busy = false;
        notify();
    };

    runGit({"status", "--porcelain=v1", "-z", "--untracked-files=all"}, [this, generation, finish](CommandResult result) {
        if (generation != m_generation)
            return;
        if (result.ok()) {
            std::vector<Change> changes;
            const std::vector<std::string_view> fields = splitNull(result.output);
            for (size_t i = 0; i < fields.size(); ++i) {
                const std::string_view entry = fields[i];
                if (entry.size() < 4)
                    continue;
                Change change;
                change.index = entry[0];
                change.worktree = entry[1];
                change.path = std::string(entry.substr(3));
                if ((change.index == 'R' || change.index == 'C' || change.worktree == 'R' || change.worktree == 'C')
                    && i + 1 < fields.size()) {
                    change.oldPath = std::string(fields[++i]);
                }
                changes.push_back(std::move(change));
            }
            m_state.changes = std::move(changes);
        }
        finish();
    });

    runGit({"for-each-ref", "--format=%(refname:short)%00%(HEAD)%00%(upstream:short)", "refs/heads"},
           [this, generation, finish](CommandResult result) {
               if (generation != m_generation)
                   return;
               if (result.ok()) {
                   std::vector<Branch> branches;
                   for (std::string_view line : splitLines(result.output)) {
                       if (line.empty())
                           continue;
                       const std::vector<std::string_view> fields = splitNull(line);
                       if (fields.empty())
                           continue;
                       Branch branch;
                       branch.name = decodeCountField(fields[0]);
                       if (fields.size() > 1)
                           branch.current = fields[1] == "*";
                       if (fields.size() > 2)
                           branch.upstream = decodeCountField(fields[2]);
                       branches.push_back(std::move(branch));
                   }
                   m_state.branches = std::move(branches);
               }
               finish();
           });

    runGit({"branch", "--show-current"}, [this, generation, finish](CommandResult result) {
        if (generation != m_generation)
            return;
        if (result.ok())
            m_refreshHeadBranch = trimText(result.output);
        finish();
    });

    runGit({"log", "-n", "150", "--date=format:%b %e, %Y",
            "--pretty=format:%H%x1f%h%x1f%an%x1f%ae%x1f%ad%x1f%s%x1e"},
           [this, generation, finish](CommandResult result) {
               if (generation != m_generation)
                   return;
               if (result.ok()) {
                   std::vector<Commit> commits;
                   for (std::string_view record : splitField(result.output, '\x1e')) {
                       record = cutefish::base::strings::trimmed(record);
                       if (record.empty())
                           continue;
                       const std::vector<std::string_view> fields = splitField(record, '\x1f');
                       if (fields.size() < 6)
                           continue;
                       Commit commit;
                       commit.hash = decodeCountField(fields[0]);
                       commit.shortHash = decodeCountField(fields[1]);
                       commit.author = decodeCountField(fields[2]);
                       commit.email = decodeCountField(fields[3]);
                       commit.date = decodeCountField(fields[4]);
                       commit.subject = decodeCountField(fields[5]);
                       commits.push_back(std::move(commit));
                   }
                   m_state.commits = std::move(commits);
                   m_state.hasHead = !m_state.commits.empty();
               } else {
                   m_state.commits.clear();
                   m_state.hasHead = false;
               }
               finish();
           });

    runGit({"rev-list", "--left-right", "--count", "HEAD...@{upstream}"},
           [this, generation, finish](CommandResult result) {
               if (generation != m_generation)
                   return;
               if (result.ok()) {
                   std::istringstream stream(result.output);
                   int ahead = 0;
                   int behind = 0;
                   if (stream >> ahead >> behind) {
                       m_state.ahead = ahead;
                       m_state.behind = behind;
                   }
               } else {
                   m_state.ahead = 0;
                   m_state.behind = 0;
               }
               finish();
           });

    runGit({"remote", "get-url", "origin"}, [this, generation, finish](CommandResult result) {
        if (generation != m_generation)
            return;
        m_state.remoteUrl = result.ok() ? trimText(result.output) : std::string();
        finish();
    });

    runGit({"var", "GIT_AUTHOR_IDENT"}, [this, generation, finish](CommandResult result) {
        if (generation != m_generation)
            return;
        m_state.authorName.clear();
        m_state.authorEmail.clear();
        if (result.ok()) {
            const std::string identity = trimText(result.output);
            const size_t open = identity.find('<');
            const size_t close = identity.find('>', open);
            if (open != std::string::npos && close != std::string::npos) {
                m_state.authorName = trimText(identity.substr(0, open));
                m_state.authorEmail = trimText(identity.substr(open + 1, close - open - 1));
            }
        }
        finish();
    });
}

void GitService::runGit(std::vector<std::string> arguments, CommandRunner::Callback done)
{
    m_runner->run("git", std::move(arguments), m_state.path, gitEnvironment(), std::move(done));
}

std::string GitService::commandError(const CommandResult& result) const
{
    return parseErrorMessage(result.output, result.error);
}

void GitService::runAction(std::vector<std::string> arguments, std::string successMessage, Completion done,
                           bool refreshAfter, std::vector<std::string> environment)
{
    if (!canAct()) {
        if (onNotice)
            onNotice(tr("Wait for the current operation to finish."), true);
        return;
    }

    setBusy(true);
    if (environment.empty())
        environment = gitEnvironment();
    m_runner->run("git", std::move(arguments), m_state.path, std::move(environment),
                  [this, successMessage = std::move(successMessage), done = std::move(done),
                   refreshAfter](CommandResult result) {
                      if (!m_state.valid)
                          return;
                      if (!result.ok()) {
                          const std::string message = commandError(result);
                          setBusy(false);
                          if (done)
                              done(false, message);
                          if (onNotice)
                              onNotice(message.empty() ? tr("Git failed.") : message, true);
                          return;
                      }
                      if (done)
                          done(true, {});
                      if (!successMessage.empty() && onNotice)
                          onNotice(successMessage, false);
                      if (refreshAfter) {
                          startRefresh();
                      } else {
                          setBusy(false);
                      }
                  });
}

void GitService::toggleStaged(const Change& change)
{
    if (!canAct())
        return;
    std::vector<std::string> arguments;
    if (change.fullyStaged()) {
        if (m_state.hasHead) {
            arguments = {"restore", "--staged"};
            addPaths(arguments, change);
        } else {
            arguments = {"rm", "-r", "--cached", "--ignore-unmatch"};
            addPaths(arguments, change);
        }
    } else {
        arguments = {"add", "-A"};
        addPaths(arguments, change);
    }
    runAction(std::move(arguments), {});
}

void GitService::stageAll()
{
    if (!canAct())
        return;
    runAction({"add", "-A"}, {});
}

void GitService::unstageAll()
{
    if (!canAct())
        return;
    if (m_state.hasHead)
        runAction({"restore", "--staged", "--", "."}, {});
    else
        runAction({"rm", "-r", "--cached", "--ignore-unmatch", "--", "."}, {});
}

void GitService::discardChange(const Change& change)
{
    if (!canAct() || change.path.empty())
        return;

    namespace fs = std::filesystem;
    std::error_code ec;
    const bool removeWorkingFile = change.untracked() || (!m_state.hasHead && change.staged());
    if (removeWorkingFile) {
        fs::remove_all(fs::path(m_state.path) / change.path, ec);
        if (ec) {
            if (onNotice)
                onNotice(tr("The file could not be removed."), true);
            return;
        }
    }

    if (!m_state.hasHead && change.staged()) {
        setBusy(true);
        std::vector<std::string> arguments = {"rm", "-r", "--cached", "--ignore-unmatch"};
        addPaths(arguments, change);
        m_runner->run("git", std::move(arguments), m_state.path, gitEnvironment(), [this](CommandResult result) {
            if (!m_state.valid)
                return;
            if (!result.ok()) {
                const std::string message = commandError(result);
                setBusy(false);
                if (onNotice)
                    onNotice(message.empty() ? tr("Git failed.") : message, true);
                return;
            }
            startRefresh();
        });
        return;
    }

    if (change.untracked()) {
        setBusy(true);
        startRefresh();
        return;
    }

    if (!m_state.hasHead) {
        // New files in an unborn repository have nothing to restore from.
        setBusy(true);
        startRefresh();
        return;
    }

    std::vector<std::string> arguments = {"restore", "--source=HEAD", "--staged", "--worktree"};
    addPaths(arguments, change);
    runAction(std::move(arguments), {});
}

void GitService::commit(std::string summary, std::string description, Completion done)
{
    if (!canAct())
        return;
    summary = trimText(summary);
    description = trimText(description);
    if (summary.empty()) {
        if (onNotice)
            onNotice(tr("Write a summary for the commit."), true);
        if (done)
            done(false, tr("Write a summary for the commit."));
        return;
    }
    if (m_state.stagedCount() == 0) {
        if (onNotice)
            onNotice(tr("Stage changes before committing."), true);
        if (done)
            done(false, tr("Stage changes before committing."));
        return;
    }

    std::vector<std::string> arguments = {"commit", "-m", summary};
    if (!description.empty()) {
        arguments.push_back("-m");
        arguments.push_back(description);
    }
    const std::string branch = m_state.headBranch.empty() ? tr("the current branch") : m_state.headBranch;
    runAction(std::move(arguments), tr("Committed to ") + branch + ".", std::move(done));
}

void GitService::fetch()
{
    if (!canAct())
        return;
    if (m_state.remoteUrl.empty()) {
        if (onNotice)
            onNotice(tr("This repository has no remote."), true);
        return;
    }
    runAction({"fetch", "--prune", "--all"}, tr("Fetched from the remote."), {}, true,
              gitEnvironmentFor(m_state.remoteUrl));
}

void GitService::pull()
{
    if (!canAct())
        return;
    if (m_state.headBranch.empty()) {
        if (onNotice)
            onNotice(tr("Check out a branch before pulling."), true);
        return;
    }
    if (m_state.upstream.empty()) {
        if (onNotice)
            onNotice(tr("This branch has no upstream branch."), true);
        return;
    }
    runAction({"pull", "--ff-only"}, tr("Pulled changes."), {}, true,
              gitEnvironmentFor(m_state.remoteUrl));
}

void GitService::push()
{
    if (!canAct())
        return;
    if (m_state.headBranch.empty()) {
        if (onNotice)
            onNotice(tr("Check out a branch before pushing."), true);
        return;
    }
    if (m_state.remoteUrl.empty()) {
        if (onNotice)
            onNotice(tr("This repository has no remote."), true);
        return;
    }
    std::vector<std::string> arguments = {"push"};
    std::string message = tr("Pushed changes.");
    if (m_state.upstream.empty()) {
        const std::string remote = "origin";
        arguments = {"push", "-u", remote, m_state.headBranch};
        message = tr("Pushed and set the upstream branch.");
    }
    runAction(std::move(arguments), std::move(message), {}, true, gitEnvironmentFor(m_state.remoteUrl));
}

void GitService::checkoutBranch(std::string branch)
{
    if (!canAct() || branch.empty() || branch == m_state.headBranch)
        return;
    runAction({"checkout", std::move(branch)}, tr("Switched branches."));
}

void GitService::setRemote(std::string url, Completion done)
{
    if (!canAct()) {
        if (done)
            done(false, tr("Wait for the current operation to finish."));
        return;
    }
    url = normalizeCloneUrl(std::move(url));
    if (url.empty()) {
        if (done)
            done(false, tr("Enter a remote URL."));
        return;
    }
    std::vector<std::string> arguments;
    if (m_state.remoteUrl.empty())
        arguments = {"remote", "add", "origin", std::move(url)};
    else
        arguments = {"remote", "set-url", "origin", std::move(url)};
    runAction(std::move(arguments), tr("Remote saved."), std::move(done));
}

void GitService::createBranch(std::string branch)
{
    if (!canAct())
        return;
    branch = trimText(branch);
    if (branch.empty() || branch.front() == '-' || branch.find_first_of(" \t\n") != std::string::npos) {
        if (onNotice)
            onNotice(tr("Enter a valid branch name."), true);
        return;
    }
    runAction({"checkout", "-b", std::move(branch)}, tr("Created and checked out the branch."));
}

void GitService::loadWorkingDiff(const Change& change, DiffCallback done)
{
    if (!m_state.valid) {
        if (done)
            done({{}, tr("Open a repository first."), 0, 0, false});
        return;
    }

    if (change.untracked()) {
        GitDiff diff;
        diff.text = makeUntrackedDiff(m_state.path, change.path, diff.error, diff.binary);
        if (diff.binary) {
            diff.text = "Binary file not shown.\n";
        } else if (!diff.error.empty()) {
            if (done)
                done(std::move(diff));
            return;
        } else if (diff.text.empty()) {
            diff.text = "diff --git a/" + change.path + " b/" + change.path + "\nnew file mode 100644\n";
        }
        countDiff(diff.text, diff);
        if (done)
            done(std::move(diff));
        return;
    }

    const bool wantStaged = change.staged();
    const bool wantUnstaged = change.unstaged();
    auto text = std::make_shared<std::string>();
    auto error = std::make_shared<std::string>();

    const auto appendResult = [text, error](const CommandResult& result) {
        if (!result.ok()) {
            *error = parseErrorMessage(result.output, result.error);
            return false;
        }
        if (!text->empty() && !result.output.empty())
            *text += '\n';
        *text += result.output;
        return true;
    };

    const auto finish = [text, error, done] {
        GitDiff diff;
        diff.text = *text;
        diff.error = *error;
        if (diff.error.empty()) {
            // The file's own heading is already the diff panel's title.
            if (diff.text.starts_with("diff --git ")) {
                const size_t newline = diff.text.find('\n');
                if (newline != std::string::npos)
                    diff.text.erase(0, newline + 1);
            }
            countDiff(diff.text, diff);
        }
        if (done)
            done(std::move(diff));
    };

    if (m_state.hasHead) {
        std::vector<std::string> arguments = {"diff", "--no-color", "--no-ext-diff", "--unified=3", "HEAD"};
        addPaths(arguments, change);
        m_runner->run("git", std::move(arguments), m_state.path, gitEnvironment(),
                      [appendResult, finish](CommandResult result) {
                          appendResult(result);
                          finish();
                      });
        return;
    }

    std::vector<std::string> baseArguments = {"diff", "--no-color", "--no-ext-diff", "--unified=3"};
    auto withPaths = [baseArguments, change](bool cached) {
        std::vector<std::string> arguments = baseArguments;
        if (cached)
            arguments.push_back("--cached");
        addPaths(arguments, change);
        return arguments;
    };

    if (wantStaged && wantUnstaged) {
        m_runner->run("git", withPaths(true), m_state.path, gitEnvironment(),
                      [this, appendResult, finish, withPaths](CommandResult stagedResult) {
                          if (!appendResult(stagedResult)) {
                              finish();
                              return;
                          }
                          m_runner->run("git", withPaths(false), m_state.path, gitEnvironment(),
                                        [appendResult, finish](CommandResult unstagedResult) {
                                            appendResult(unstagedResult);
                                            finish();
                                        });
                      });
        return;
    }

    m_runner->run("git", withPaths(wantStaged), m_state.path, gitEnvironment(),
                  [appendResult, finish](CommandResult result) {
                      appendResult(result);
                      finish();
                  });
}

void GitService::loadCommitDiff(const Commit& commit, DiffCallback done)
{
    if (!m_state.valid || commit.hash.empty()) {
        if (done)
            done({{}, tr("Choose a commit first."), 0, 0, false});
        return;
    }
    m_runner->run("git", {"show", "--no-color", "--no-ext-diff", "--unified=3", "--format=", commit.hash},
                  m_state.path, gitEnvironment(), [done](CommandResult result) {
                      GitDiff diff;
                      if (!result.ok()) {
                          diff.error = parseErrorMessage(result.output, result.error);
                      } else {
                          diff.text = result.output;
                          countDiff(diff.text, diff);
                      }
                      if (done)
                          done(std::move(diff));
                  });
}

void GitService::cloneRepository(std::string url, std::string path, std::function<void(std::string)> progress,
                                 Completion done)
{
    namespace fs = std::filesystem;
    url = normalizeCloneUrl(std::move(url));
    path = trimText(path);
    if (url.empty()) {
        if (done)
            done(false, tr("Enter a repository URL."));
        return;
    }
    if (path.empty()) {
        if (done)
            done(false, tr("Choose where to clone the repository."));
        return;
    }

    const fs::path destination(path);
    std::error_code ec;
    if (fs::exists(destination, ec)) {
        if (!fs::is_directory(destination, ec) || !fs::is_empty(destination, ec)) {
            if (done)
                done(false, tr("The destination folder is not empty."));
            return;
        }
    }
    fs::create_directories(destination.parent_path(), ec);
    if (ec) {
        if (done)
            done(false, tr("The destination folder cannot be created."));
        return;
    }

    auto progressCopy = progress;
    m_runner->run("git", {"clone", "--progress", url, path}, destination.parent_path().string(),
                  gitEnvironmentFor(url),
                  [this, path, progress = progressCopy, done = std::move(done)](CommandResult result) {
                      if (!result.ok()) {
                          const std::string message = commandError(result);
                          if (done)
                              done(false, message.empty() ? tr("The repository could not be cloned.") : message);
                          return;
                      }
                      if (progress)
                          progress(tr("Clone complete. Opening the repository..."));
                      openRepository(path, [done = std::move(done)](bool success, std::string message) {
                          if (done)
                              done(success, std::move(message));
                      });
                  },
                  {}, [progress = progress](std::string_view chunk) {
                      if (progress) {
                          const std::string line = lastProgressLine(chunk);
                          if (!line.empty())
                              progress(line);
                      }
                  });
}

void GitService::createRepository(std::string parent, std::string name, Completion done)
{
    namespace fs = std::filesystem;
    parent = trimText(parent);
    name = trimText(name);
    if (name.empty() || name == "." || name == ".." || name.find('/') != std::string::npos
        || name.find('\\') != std::string::npos) {
        if (done)
            done(false, tr("Enter a valid repository name."));
        return;
    }
    if (parent.empty()) {
        if (done)
            done(false, tr("Choose where to create the repository."));
        return;
    }

    const fs::path destination = fs::path(parent) / name;
    std::error_code ec;
    if (fs::exists(destination, ec) && (!fs::is_directory(destination, ec) || !fs::is_empty(destination, ec))) {
        if (done)
            done(false, tr("That folder already exists and is not empty."));
        return;
    }
    fs::create_directories(parent, ec);
    if (ec) {
        if (done)
            done(false, tr("The repository folder cannot be created."));
        return;
    }

    m_runner->run("git", {"init", "-b", "main", destination.string()}, parent, gitEnvironment(),
                  [this, destination, done = std::move(done)](CommandResult result) {
                      if (!result.ok()) {
                          const std::string message = commandError(result);
                          if (done)
                              done(false, message.empty() ? tr("The repository could not be created.") : message);
                          return;
                      }
                      openRepository(destination.string(), [done = std::move(done)](bool success,
                                                                                    std::string message) {
                          if (done)
                              done(success, std::move(message));
                      });
                  });
}

} // namespace cutegit
