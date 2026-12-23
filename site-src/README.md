# Website source

The pages in `docs/<lang>/index.html` and `docs/index.html` are **generated**: do not edit them by hand.

- Text of the guide: `pages/<lang>.html` (one per language; `{{Context:key}}` is replaced by the app's own text).
- Generator: `build.py` (Python 3, no extra packages). Style: `../docs/assets/site.css`.

Regenerate and publish from the `main` checkout (it creates this working tree if needed, pulls, generates and
asks before commit and push):

```bash
./scripts/update_website.sh            # --no-push, --no-commit, --yes, --dir PATH; see --help
```

Or only generate, from this branch's working tree, with a checkout of `main` next to it:

```bash
python3 site-src/build.py                      # reads ../ZowiDesktop/i18n
python3 site-src/build.py --i18n PATH/TO/i18n  # or point at the app's i18n folder
```

Try it before publishing, like GitHub Pages does:

```bash
python3 -m http.server 8000 -d docs            # then open http://localhost:8000/
```

Full guide (publishing, screenshots without personal data, adding a language):
[docs/project/WEBSITE_HOWTO.md](https://github.com/eduardomillan/ZowiDesktop/blob/main/docs/project/WEBSITE_HOWTO.md)
on `main`.
