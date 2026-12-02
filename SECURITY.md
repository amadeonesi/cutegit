# Security

## GitHub tokens

CuteGit never stores a GitHub token in its source code or in a repository.
When a token is added, it is written to:

```
~/.config/cutefish/cutegit-github.json
```

with mode `0600`. The GitHub REST API receives the token over standard input
to curl, not as a command-line argument. Git network commands receive it as
environment-based configuration, so it is not written into a remote URL or
into `.git/config`.

Removing an account from CuteGit removes its token from that file. Revoke a
token on GitHub if it may have been exposed; changing the token in CuteGit
does not revoke the old one at GitHub.

## Reporting

Please report security issues privately to the project maintainer rather than
opening a public issue. Include the CuteGit version and the affected flow,
without including a real token.
