# APT_REPO_HOWTO.md — A generic apt repository (ZowiDesktop and future projects)

> Historical proposal for a generic apt repository. A separate signed
> [EduTicTac repository](https://edutictac.es/repositoris.html) now distributes
> ZowiDesktop and other projects, synchronizing stable GitHub Releases daily.
> Its actual design and operation are documented in
> [edutictac-packages](https://git.edutictac.es/Edutictac/edutictac-packages).
> The proposal below does not describe that implementation. The project's
> original `gh-pages` repository remains separate and can still be published
> optionally.

## Table of contents

- [Idea](#idea)
- [Layout (standard)](#layout-standard)
- [One GPG key for the repo](#one-gpg-key-for-the-repo)
- [Tools that generate the repo](#tools-that-generate-the-repo)
- [User side (goes in the install guide)](#user-side-goes-in-the-install-guide)
- [Recommendation](#recommendation)
- [To decide first](#to-decide-first)
- [Next step](#next-step)
- [Related](#related)

## Idea

A **dedicated repository** (e.g. `eduardomillan/apt`, served with GitHub Pages),
separate from the code of any project. It only holds the `.deb` files and the
signed metadata. Every project uploads its own `.deb` files to it at the end of its
release.

Why separate it from the project:

- It has its own stable URL (e.g. `https://eduardomillan.github.io/apt/`).
- The project website and the apt repo no longer share a branch (today `docs/` on
  `gh-pages` holds both, and deleting it would wipe the website).
- One repo and one key for all the packages: users add the source once.

## Layout (standard)

```
dists/<suite>/<component>/binary-<arch>/Packages(.gz)
dists/<suite>/Release  +  InRelease  +  Release.gpg
pool/<component>/<initial>/<package>/*.deb
```

- **Suite:** the distribution codename (`jammy`, `noble`, as today). Suites can
  share the same pool.
- **Component:** `main` for everything. `testing` can hold prereleases (like 0.10.5).
- **Architectures:** `amd64` and, if needed later, `arm64`.

## One GPG key for the repo

- Users import it once and get every package.
- Better a **dedicated signing subkey**, with the master key stored elsewhere.
- A new generic repo means a new key if the current one only signs ZowiDesktop:
  users would have to import the new one.

## Tools that generate the repo

| Tool | Fits when… |
|---|---|
| **aptly** (already used by `packaging/publish-apt-repo.sh`) | Snapshots, several suites, publishing to a static directory. The most comfortable for this case. |
| **reprepro** | Something simpler and declarative (a `conf/distributions` file); enough for a couple of suites. |
| `dpkg-scanpackages` + `apt-ftparchive` | Very manual; only worth it for tiny repos. |

The flow is always the same: add the `.deb`, update the repo, sign, publish the
static files.

## User side (goes in the install guide)

```bash
curl -fsSL https://<host>/keyring.gpg | sudo tee /usr/share/keyrings/eduardo.gpg >/dev/null
echo "deb [signed-by=/usr/share/keyrings/eduardo.gpg] https://<host>/apt noble main" \
  | sudo tee /etc/apt/sources.list.d/eduardo.list
sudo apt update && sudo apt install zowidesktop
```

`signed-by` with its own keyring is the current way; `apt-key` is deprecated.

## Recommendation

1. **Create the separate `apt` repo** and move there what `publish-apt-repo.sh`
   publishes today. Keep the old URL working (redirect, or both in parallel for a while)
   so already-installed sources keep updating.
2. **Keep aptly**, but with a generic repo and key and no ZowiDesktop references
   inside the script.
3. **A reusable workflow:** the apt repo exposes a `workflow_dispatch` (or
   `repository_dispatch`) that receives a release URL, downloads the `.deb` files,
   adds them and republishes. Each project only triggers it when its release ends.
4. **Bigger repos or heavy history:** consider a bucket (S3, Cloudflare R2) instead of
   git. `.deb` files bloat the repo and GitHub Pages has size limits (~1 GB
   recommended). Not needed yet with a few projects and few packages.

## To decide first

- **Name and domain:** is `eduardomillan.github.io/apt` enough, or a own domain?
  Changing it later forces every user to update their sources list.
- **Key:** create a new one dedicated to the generic repo.
- **Who publishes:** only from the local machine with the key (as now), or from
  GitHub Actions with the key as a secret (`APT_GPG_PRIVATE_KEY` and
  `APT_GPG_PASSPHRASE` are already foreseen in `release.yml`).

## Next step

Review `packaging/publish-apt-repo.sh` and propose the concrete design of the new
repo and its workflow, before changing anything.

## Related

- `docs/project/RELEASE.md` and `docs/project/WORKFLOWS_HOWTO.md` — current release
  and apt publishing flow.
- `.local/TODO.md` — "Configure an APT repository" is still open in `PLANNING.md`
  (Future milestones).
