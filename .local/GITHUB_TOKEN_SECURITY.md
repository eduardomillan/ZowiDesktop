# GitHub token security in the `origin` remote

> Date: 2026-09-08. Note created after reviewing this repository's remote.

## Contents

- [What happened](#what-happened)
- [Why this is a risk](#why-this-is-a-risk)
- [What to do (recommended order)](#what-to-do-recommended-order)
- [Credential helper reference (for beginners)](#credential-helper-reference-for-beginners)

## What happened

This repository's `origin` remote used a URL containing an embedded GitHub
access token:

```
https://<username>:<token-ghp_...>@github.com/eduardomillan/ZowiDesktop.git
```

That token is a master key to the account: anyone who has it can push to,
read, delete, etc. the repositories.

## Why this is a risk

1. **It has not been committed or pushed to GitHub** — the token is not in the
   repository commits, so it is not published there. This is the good news.
2. **But it is exposed locally**:
   - It appears in `git remote -v` (it was also printed in previous session
     outputs, so it must be considered *leaked*).
   - Anyone who copies the project folder, reads `.git/config` or collects the
     command history gets the key.
   - It lives in plain text, embedded in the URL, instead of in a secure
     credential store.

Rule of thumb: when a token appears in a log, chat or file, consider it
**leaked**, and **revoke** and regenerate it.

## What to do (recommended order)

1. **Revoke/regenerate the token on GitHub**: GitHub Settings →
   *Developer settings* → *Personal access tokens* → revoke or regenerate the
   exposed token. This immediately makes it unusable.
2. **Remove the token from the URL** (done in this repository):
   ```
   git remote set-url origin https://github.com/eduardomillan/ZowiDesktop.git
   ```
3. **Authenticate without typing tokens**: use `gh auth login` (GitHub CLI) or
   the system credential helper (`git config --global credential.helper`, for
   example `libsecret` on Linux). Git asks for credentials once and stores them
   in the system keyring.

## Credential helper reference (for beginners)

### The idea in one sentence

Git needs a "password" whenever it interacts with GitHub (fetch, push, clone…)
to prove who you are. A *credential helper* is responsible for **storing and
providing that password in a secure safe**, so you do not have to type it for
every command or (much less) leave it written in files or URLs.

### The doorman analogy

Think of your GitHub account as a building with a doorman (Git). Before letting
you in, the doorman asks for your ID:

- **Without a helper**: you have to take out your ID every time. Some "clever"
  people also decided to leave the ID written on the door (a URL containing the
  token) — exactly what happened in this repository. A terrible idea: anyone
  passing by can see it.
- **With a helper**: the ID is stored in the building's safe (the operating
  system keyring). The doorman gets it for you the first time you need it, puts
  it in the safe, and from then on you do not have to show it again. You verify
  yourself once (like signing for a package) and that is it.

### Exactly what it does and when

1. The first time you run `git push` (or clone/fetch), Git needs credentials.
2. Git asks the credential helper: "Do you have credentials stored for
   github.com?".
   - **Yes** → the helper provides them, Git uses them and continues. You never
     see them.
   - **No** → Git asks for them in the terminal (sometimes in a system dialog:
     "Enter your username and password"), and **the helper stores them** in the
     safe for next time.
3. From then on, the flow is automatic: credentials live **encrypted** in the
   system keyring, not in `.git/config` or the command history.

### Types of helper (worst to best)

| Helper | How it stores credentials | Secure? | Purpose |
|---|---|---|---|
| `store` | Plain-text file at `~/.git-credentials` | 🔴 NO — exactly what we want to avoid | Only for temporary/headless environments |
| `cache` | In memory (RAM) for a limited time | 🟡 Medium — disappears on shutdown | Avoid retyping during a long session |
| `libsecret` / `secret-service` | In the GNOME/KDE keyring | 🟢 Yes — encrypted by the system | **Recommended** on desktop Linux |
| `osxkeychain` | In the macOS Keychain | 🟢 Yes | **Recommended** on macOS |
| Git Credential Manager | In the Windows secure store / winget | 🟢 Yes | **Recommended** on Windows (included by default) |

### How to see your current helper

```bash
git config --global --get credential.helper   # show the global helper, if any
git config --get credential.helper           # helper for the current repository
```

If nothing appears, none is configured: Git will ask for credentials on every
operation (and with a token-free URL, this is what you will see when pushing).

### How to configure it

**Linux (GNOME/KDE)**, use the keyring with `libsecret`:

```bash
sudo apt install libsecret-1-0 libsecret-1-dev
git config --global credential.helper libsecret
```

**Simple alternative** (stores plain text; only if you accept the risk):

```bash
git config --global credential.helper store      # ⚠️ plain text in ~/.git-credentials
```

**macOS**:

```bash
git config --global credential.helper osxkeychain
```

**Windows**: Git for Windows already has *Git Credential Manager* configured by
default; nothing needs to be done.

### The most convenient alternative: GitHub CLI (`gh`)

Install `gh` (GitHub CLI) and authenticate once:

```bash
sudo apt install gh        # Linux
brew install gh            # macOS
# or download it from https://cli.github.com

gh auth login              # opens the browser; sign in once
gh auth setup-git          # makes Git use gh credentials
```

After that, `git push`, `git fetch`, etc. work without typing anything: Git
delegates authentication to `gh`. In addition, `gh` lets you easily revoke the
login (`gh auth logout`) if you stop using the machine.

### What you will see when pushing after cleaning the URL

1. If a helper or `gh` is configured → it works as usual (asks for credentials
   the first time, then not again).
2. If neither is configured → Git will print an error asking for credentials or
   ask for them in the terminal:
   ```
   Username for 'https://github.com': …
   Password for 'https://eduardo@github.com': …
   ```
   Enter **the token** for "Password" (not the account password) — and if the
   helper is properly configured, it will be stored in the keyring, not in URLs.

### Everyday summary

- The token must **never** appear in a remote URL, a commit or a README. If it
  appears in any log/chat/file → **revoke it immediately**.
- Configure the system credential helper once (or use `gh auth login`).
- Credentials stay encrypted in the keyring and you do not need to think about
  them again.
