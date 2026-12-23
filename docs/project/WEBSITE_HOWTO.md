# Website (user guide) — How To

The project website is the **user guide** of the app, in its nine languages. It lives on the `gh-pages`
branch, not in `main`, and GitHub Pages serves that branch's `docs/` folder at
<https://eduardomillan.github.io/ZowiDesktop/>.

## Table of contents

- [What is on gh-pages](#what-is-on-gh-pages)
- [How the pages are made](#how-the-pages-are-made)
- [Regenerate the website](#regenerate-the-website)
- [Change the text of the guide](#change-the-text-of-the-guide)
- [New screenshots](#new-screenshots)
- [Add a language](#add-a-language)
- [Links from the app](#links-from-the-app)

## What is on gh-pages

| Path | What it is |
| --- | --- |
| `docs/index.html` | Landing page: the nine languages; it jumps to the browser's language when it is one of them. Generated. |
| `docs/<lang>/index.html` | The guide in each language (`es ca en fr bg de it pt ru`). Generated: **do not edit by hand**. |
| `docs/assets/site.css` | Shared style (the app's greens). Edited by hand. |
| `docs/screenshots/` | The pictures of the guide. The old `*_screen.png` files stay because older READMEs link them. |
| `site-src/build.py` | The generator. |
| `site-src/pages/<lang>.html` | The text of the guide in each language: the only files to edit for content. |
| `docs/dists`, `docs/pool`, `docs/keyring.gpg`, `.nojekyll` | The old signed apt repository. **Never delete `docs/`**. |

## How the pages are made

Each `site-src/pages/<lang>.html` holds only the body of the page. `build.py` wraps it with the shared header
(language menu), the table of contents (built from the `<h2 id="…">` headings) and the footer, and writes
`docs/<lang>/index.html`.

- **App texts, not copies.** `{{Context:key}}` is replaced by the app's own translation of that key
  (`i18n/zowi_<locale>.json` of `main`), so the guide names buttons and screens exactly as the app does, and
  follows any later change of a translation. `{{Context:key|value}}` also fills in its `%1`
  (`{{WizardFoundScreen.qml:pair_button|1234}}` → "Pair with 1234"). A key missing in a language falls back to
  English and is reported; an unknown key stops the build.
- **Metadata** goes in comments at the top of each page: `<!-- title: … -->`, `<!-- lead: … -->`,
  `<!-- toc: … -->` (title of the contents box) and `<!-- footer: … -->`.
- Keep the same `id`s of the `<h2>` headings in every language: the internal links use them.

## Regenerate the website

**With the script (recommended),** from this repository:

```bash
./scripts/update_website.sh              # generate, then ask before commit and before push
./scripts/update_website.sh --no-push    # commit only; check it in a browser, push by hand
./scripts/update_website.sh --no-commit  # only generate
./scripts/update_website.sh --yes        # no questions: commit and push
```

It does every step below: it creates the `gh-pages` working tree the first time (next to the repository, in
`../ZowiDesktop-gh-pages`; another path with `--dir PATH` or `ZOWI_GHPAGES_DIR`), brings it up to date
(`git pull --ff-only`), generates the pages with this checkout's `i18n/`, stops if nothing changed, and
otherwise lists the changed files and asks before committing and before pushing. It only stages the generated
site and its sources, never the apt repository. If `i18n/` has uncommitted changes it says so, because the
guide will use them. `--message` sets the commit message; `--help` lists every option.

**By hand,** the same steps: the generator needs Python 3 (no extra packages) and a checkout of `main` for
the translations, best with a second working tree for `gh-pages` next to the repository:

```bash
cd ~/ZowiDesktop
git worktree add ../ZowiDesktop-gh-pages gh-pages   # once
cd ../ZowiDesktop-gh-pages
git pull --ff-only                                  # gh-pages may have moved
python3 site-src/build.py                           # reads ../ZowiDesktop/i18n
# or: python3 site-src/build.py --i18n /path/to/ZowiDesktop/i18n
```

Check the result in a browser (`xdg-open docs/en/index.html`), then commit and push `gh-pages`:

```bash
git add docs/index.html docs/assets docs/screenshots docs/?? site-src
git commit -m "Regenerate the user guide"
git push origin gh-pages
```

GitHub Pages publishes it in a minute or two. Regenerate it whenever the app's texts change (new translations,
renamed buttons), so the guide keeps using the same words. Git allows `gh-pages` in only one working tree: if
it already has one, use that folder.

## Change the text of the guide

1. Edit `site-src/pages/en.html` first, then the same paragraph in the other eight pages.
2. Prefer `{{Context:key}}` for anything the app shows (button labels, screen titles, notices): look the key up
   in `i18n/zowi_en_US.json` of `main`.
3. Keep the tone of the app: short, simple, friendly sentences for children of about 12; the "For teachers
   and administrators" section can be more technical.
4. Regenerate and check at least one language in the browser.

## New screenshots

The guide and the READMEs share the same pictures: `docs/images/screenshots/` in `main` and
`docs/screenshots/` in `gh-pages` (copy them across). They are taken in English, at 1440×810, with a robot
connected, and **must not show personal or identifying data**: blur the robot's Bluetooth address, the battery
level and the player numbers (top bar, ranking window, scan list) before committing, for example with
ImageMagick:

```bash
convert shot.png -region 146x24+775+25 -blur 0x9 shot.png   # region = WxH+X+Y of the area to hide
```

## Add a language

1. The app must support it first (`TranslationEngine::availableLocales()`, `i18n/zowi_<locale>.json`).
2. Add it to `LANGS` in `site-src/build.py` (short code, locale, name in its own language), in the order of the
   app's start screen.
3. Write `site-src/pages/<code>.html` (copy `en.html` and translate the text outside the `{{…}}`).
4. Regenerate: the language menu of every page and the landing page include it.

## Links from the app

- **Welcome → Learn more** opens `know_more` + `/` + the two-letter language (`…/ZowiDesktop/es`), so every
  language needs its folder.
- **Settings → Help** opens `help_url` (the landing page), which jumps to the browser's language.

Both keys are in `src/config.json` and documented in [CONFIG_HOWTO.md](CONFIG_HOWTO.md).
