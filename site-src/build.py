#!/usr/bin/env python3
"""Build the Zowi Desktop user guide (docs/<lang>/index.html and docs/index.html).

Usage:
    python3 site-src/build.py [--i18n PATH_TO_ZowiDesktop/i18n]

Each language has one page body in site-src/pages/<lang>.html. Inside it:
  {{Context:key}}  (or {{Context:key|value}} to fill in its %1) is replaced by the app's own text (i18n/zowi_<locale>.json),
                   so the guide uses the same words as the buttons. Missing keys
                   fall back to English and are reported.
  <h2 id="...">    each heading starts a section of the side menu.
  <h3>             subheadings get an id (<section id>-<n>) and go in the menu.
  <!-- title: ... -->, <!-- lead: ... -->, <!-- toc: ... --> (menu title),
  <!-- top: ... --> (back-to-top link), <!-- lang: ... --> (name of the language menu),
  <!-- footer: ... -->
                   page metadata (first lines of the file).
"""
import argparse
import html
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "site-src"
OUT = ROOT / "docs"

# Order of the language menu: same as the start screen of the app.
LANGS = [
    ("es", "es_ES", "Español"),
    ("ca", "ca_ES", "Català"),
    ("va", "va_ES", "Valencià"),
    ("en", "en_US", "English"),
    ("fr", "fr_FR", "Français"),
    ("bg", "bg_BG", "Български"),
    ("de", "de_DE", "Deutsch"),
    ("it", "it_IT", "Italiano"),
    ("pt", "pt_PT", "Português"),
    ("ru", "ru_RU", "Русский"),
]

# Language tags for lang/hreflang where the folder name is not one.
BCP47 = {"va": "ca-ES-valencia"}

PAGE = """<!DOCTYPE html>
<html lang="{html_lang}">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>{title}</title>
<link rel="stylesheet" href="../assets/site.css">
</head>
<body>
<header class="top">
  <button class="menu-btn" type="button" aria-controls="sidebar" aria-expanded="false">☰ <span>{toc_title}</span></button>
  <a class="brand" href="../{code}/">Zowi Desktop</a>
  <details class="langs">
    <summary aria-label="{lang_label}" title="{lang_label}"><span class="globe" aria-hidden="true">🌐</span> <span>{lang_name}</span></summary>
    <ul>{langs}</ul>
  </details>
</header>
<div class="layout">
<aside class="side" id="sidebar">
<nav aria-label="{toc_title}">
<p class="side-title">{toc_title}</p>
<ol>{toc}</ol>
</nav>
</aside>
<main id="content">
<h1 id="top">{title}</h1>
<p class="lead">{lead}</p>
{body}
</main>
</div>
<footer>{footer}</footer>
<script src="../assets/site.js"></script>
</body>
</html>
"""

INDEX = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Zowi Desktop</title>
<link rel="stylesheet" href="assets/site.css">
</head>
<body class="landing">
<main>
<img class="hero" src="screenshots/splash.png" alt="Zowi Desktop">
<h1>Zowi Desktop</h1>
<div class="lang-list">{links}</div>
</main>
<script>
  var langs = {codes};
  var full = (navigator.language || '').toLowerCase();
  var l = full.slice(0, 2);
  if (l === 'ca' && full.indexOf('valencia') >= 0) l = 'va';   // ca-ES-valencia
  if (langs.indexOf(l) >= 0) window.location.replace(l + '/');
</script>
</body>
</html>
"""


def plain(text):
    return re.sub(r"<[^>]+>", "", text)


def sections(body, top_label):
    """Wrap each <h2> section, number its <h3>s, add a back-to-top link and build the side menu."""
    parts = re.split(r'(?=<h2 id=")', body)
    out, toc = [parts[0]], []
    for sec in parts[1:]:
        sid, stitle = re.match(r'<h2 id="([\w-]+)">(.*?)</h2>', sec).groups()
        subs = []

        def h3(m):
            hid = f"{sid}-{len(subs) + 1}"
            subs.append((hid, m.group(1)))
            return f'<h3 id="{hid}">{m.group(1)}</h3>'

        sec = re.sub(r"<h3>(.*?)</h3>", h3, sec).rstrip()
        sec += f'\n<p class="to-top"><a href="#top">↑ {top_label}</a></p>'
        out.append(f'<section aria-labelledby="{sid}">\n{sec}\n</section>\n')
        sub = "".join(f'<li><a href="#{i}">{plain(t)}</a></li>' for i, t in subs)
        toc.append(f'<li><a href="#{sid}">{plain(stitle)}</a>'
                   + (f"<ol>{sub}</ol>" if sub else "") + "</li>")
    return "".join(out), "".join(toc)


def load_i18n(i18n_dir, locale):
    path = Path(i18n_dir) / f"zowi_{locale}.json"
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--i18n", default=str(ROOT.parent / "ZowiDesktop" / "i18n"),
                    help="the app's i18n folder (default: ../ZowiDesktop/i18n)")
    args = ap.parse_args()

    english = load_i18n(args.i18n, "en_US")
    problems = 0

    for code, locale, _name in LANGS:
        page_src = SRC / "pages" / f"{code}.html"
        if not page_src.exists():
            print(f"[{code}] no page yet, skipped", file=sys.stderr)
            continue
        src = page_src.read_text(encoding="utf-8")
        texts = load_i18n(args.i18n, locale)

        def ui(m):
            nonlocal problems
            ctx, key, arg = m.group(1), m.group(2), m.group(3)
            value = texts.get(ctx, {}).get(key)
            if value is None:
                value = english.get(ctx, {}).get(key)
                problems += 1
                print(f"[{code}] missing {ctx}:{key}, using English", file=sys.stderr)
            if value is None:
                sys.exit(f"[{code}] unknown key {ctx}:{key}")
            if arg is not None:
                value = value.replace("%1", arg)
            return html.escape(value.replace("ZOWINAME", "Zowi"))

        body = re.sub(r"\{\{([\w.]+):(\w+)(?:\|([^}]*))?\}\}", ui, src)
        meta = dict(re.findall(r"<!--\s*(\w+):\s*(.*?)\s*-->", body))
        body = re.sub(r"<!--\s*\w+:.*?-->\n?", "", body)
        body, toc = sections(body.strip(), meta["top"])
        langs = "".join(
            f'<li><a href="../{c}/"'
            + (' class="current" aria-current="page"' if c == code else "")
            + f' lang="{BCP47.get(c, c)}" hreflang="{BCP47.get(c, c)}">{n}</a></li>'
            for c, _l, n in LANGS)
        page = PAGE.format(code=code, title=meta["title"], lead=meta["lead"],
                           toc_title=meta["toc"], toc=toc, body=body.strip(),
                           footer=meta["footer"], langs=langs,
                           lang_label=meta["lang"], lang_name=_name,
                           html_lang=BCP47.get(code, code))
        out = OUT / code / "index.html"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(page, encoding="utf-8")
        print(f"wrote {out.relative_to(ROOT)}")

    links = "".join(f'<a href="{c}/" lang="{BCP47.get(c, c)}">{n}</a>' for c, _l, n in LANGS)
    codes = json.dumps([c for c, _l, _n in LANGS])
    (OUT / "index.html").write_text(INDEX.format(links=links, codes=codes), encoding="utf-8")
    print("wrote docs/index.html")
    if problems:
        print(f"{problems} text(s) fell back to English", file=sys.stderr)


if __name__ == "__main__":
    main()
