# Website source

The pages in `docs/<lang>/index.html` and `docs/index.html` are **generated**: do not edit them by hand.

- Text of the guide: `pages/<lang>.html` (one per language; `{{Context:key}}` is replaced by the app's own text).
- Generator: `build.py` (Python 3, no extra packages). Style: `../docs/assets/site.css`.

Regenerate from this branch's working tree, with a checkout of `main` next to it:

```bash
python3 site-src/build.py                      # reads ../ZowiDesktop/i18n
python3 site-src/build.py --i18n PATH/TO/i18n  # or point at the app's i18n folder
```

Full guide (worktree setup, publishing, screenshots without personal data, adding a language):
[docs/project/WEBSITE_HOWTO.md](https://github.com/eduardomillan/ZowiDesktop/blob/main/docs/project/WEBSITE_HOWTO.md)
on `main`.
