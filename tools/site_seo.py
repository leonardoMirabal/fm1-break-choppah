#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The site's pages point search engines at choppah.app (run it last, after site_style.py and the others). Only from
the launch: pages.yml runs it when the repository variable CHOPPAH_LAUNCHED is true.

  tools/site_seo.py SITE_DIR

The site is served twice: here on GitHub Pages, and on choppah.app, which proxies it (profikid/choppah-hub). Two
copies of a page split its ranking, so every page here says which one counts: a canonical link to the same path on
choppah.app (index.html -> its folder). No redirect: choppah.app fetches these pages, and a redirect would loop.
choppah.app sets its own titles, descriptions and cards (choppah-hub src/seo.js); the front page's description here
is the same as there, in place of make_site.py's."""
import re
import sys
from pathlib import Path

ORIGIN = "https://choppah.app"
HOME_DESC = ("Open-source slicer firmware for the M-VAVE FM-1: chop Amen and jungle breaks into 16 slices, "
             "throw FX pads, play MATHCORE scenes and load break packs.")


def url_of(site, page):
    rel = page.relative_to(site).as_posix()
    if rel == "index.html":
        return ORIGIN + "/"
    if rel.endswith("/index.html"):
        return f"{ORIGIN}/{rel[:-len('index.html')]}"
    return f"{ORIGIN}/{rel}"


def main(site):
    site = Path(site)
    n = 0
    for page in sorted(site.rglob("*.html")):
        s = page.read_text(encoding="utf-8")
        if "</head>" not in s:
            continue
        s = re.sub(r'\s*<link rel="canonical"[^>]*>', "", s)
        if page == site / "index.html":
            desc = f'<meta name="description" content="{HOME_DESC}">'
            s, k = re.subn(r'<meta name="description"[^>]*>', desc, s, count=1)
            if not k:
                s = s.replace("</head>", desc + "\n</head>", 1)
        s = s.replace("</head>", f'<link rel="canonical" href="{url_of(site, page)}">\n</head>', 1)
        page.write_text(s, encoding="utf-8")
        n += 1
    print(f"site_seo: {n} pages point at {ORIGIN}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])
