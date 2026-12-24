# Website (user guide) — How To

The project website is the **user guide** of the app, in its ten languages. It lives on the `gh-pages`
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
| `docs/index.html` | Landing page: the ten languages; it jumps to the browser's language when it is one of them. Generated. |
| `docs/<lang>/index.html` | The guide in each language (`es ca va en fr bg de it pt ru`: `ca` is Catalan, `va` Valencian). Generated: **do not edit by hand**. |
| `docs/assets/site.css` | Shared style (the app's greens). Edited by hand. |
| `docs/assets/site.js` | The side menu: marks the section being read, opens its subsections and works as a drawer on small screens. Edited by hand. |
| `docs/screenshots/` | The pictures of the guide. The old `*_screen.png` files stay because older READMEs link them. |
| `site-src/build.py` | The generator. |
| `site-src/pages/<lang>.html` | The text of the guide in each language: the only files to edit for content. |
| `docs/dists`, `docs/pool`, `docs/keyring.gpg`, `.nojekyll` | The old signed apt repository. **Never delete `docs/`**. |

## How the pages are made

Each `site-src/pages/<lang>.html` holds only the body of the page. `build.py` wraps it with the shared header
(language menu), the side menu and the footer, and writes `docs/<lang>/index.html`:

- **Side menu.** Every `<h2 id="…">` starts a section and an entry of the menu; its `<h3>` headings get an id
  (`<section>-1`, `<section>-2`…) and appear under it. While reading, the menu marks the current section and
  opens its subsections; on screens narrower than 900 px it hides behind a "☰ Contents" button. Without
  JavaScript it still works, showing every entry.
- **Back to top.** Each section ends with a "↑ Back to top" link, in the page's language.
- **Language menu.** A 🌐 button at the top right with the page's language opens the list of languages
  (a `<details>`, so it works without JavaScript; `site.js` closes it on a click outside or Esc). On narrow
  screens the button shows only the globe. Valencian pages are tagged `lang="ca-ES-valencia"`.

- **App texts, not copies.** `{{Context:key}}` is replaced by the app's own translation of that key
  (`i18n/zowi_<locale>.json` of `main`), so the guide names buttons and screens exactly as the app does, and
  follows any later change of a translation. `{{Context:key|value}}` also fills in its `%1`
  (`{{WizardFoundScreen.qml:pair_button|1234}}` → "Pair with 1234"). A key missing in a language falls back to
  English and is reported; an unknown key stops the build.
- **Metadata** goes in comments at the top of each page: `<!-- title: … -->`, `<!-- lead: … -->`,
  `<!-- toc: … -->` (title of the menu and of its button), `<!-- top: … -->` (the back-to-top link),
  `<!-- lang: … -->` (the name of the language menu, for screen readers) and
  `<!-- footer: … -->`.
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

## Try it before publishing

Serve the generated folder with a local web server, so it behaves like GitHub Pages (the landing page jumps to
your language, folders open their `index.html`):

```bash
./scripts/update_website.sh --no-commit          # or: python3 site-src/build.py in the gh-pages tree
python3 -m http.server 8000 -d ../ZowiDesktop-gh-pages/docs
```

Open <http://localhost:8000/> and check: the language menu, the side menu (it marks the section while you
scroll; click an entry and it jumps there), the "↑ Back to top" link at the end of each section, and a narrow
window (under 900 px, or the browser's mobile view with `Ctrl+Shift+M`), where the menu opens from the
"☰ Contents" button. Stop the server with `Ctrl+C`; then commit and push.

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

- **Welcome → Learn more** opens `know_more` + `/` + the first two letters of the app's locale
  (`…/ZowiDesktop/es`), so every language needs its folder: `ca_ES` (Catalan) opens `ca/` and `va_ES`
  (Valencian) opens `va/`. Versions up to 0.14 open `ca/` for Valencian, so they now land on the Catalan page.
- **Settings → Help** opens `help_url` + `/` + the same two letters (`…/ZowiDesktop/va/`), so the guide
  is in the language the app shows. Versions up to 0.14 open the landing page, which jumps to the
  browser's language (`ca-ES-valencia` goes to `va/`).

Both keys are in `src/config.json` and documented in [CONFIG_HOWTO.md](CONFIG_HOWTO.md).
