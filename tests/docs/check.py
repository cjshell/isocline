#!/usr/bin/env python3
"""Verify the rendered MkDocs site, links, anchors, and searchable C API entries."""

from __future__ import annotations

import json
from pathlib import Path
import re
from urllib.parse import unquote, urljoin, urlsplit

from bs4 import BeautifulSoup

ROOT = Path(__file__).resolve().parents[2]
SITE = (ROOT / "docs/site").resolve()
HEADER = ROOT / "cjsh-isocline/src/isocline.h"
BASE_URL = "https://cjshell.github.io/isocline/"


def main() -> int:
    version = "v" + (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    pages = {path: BeautifulSoup(path.read_text(encoding="utf-8"), "html.parser") for path in SITE.rglob("*.html")}
    if not pages:
        raise AssertionError(f"No built HTML pages found under {SITE}")

    ids = {path: {tag["id"] for tag in page.select("[id]")} for path, page in pages.items()}
    targets: set[tuple[Path, str]] = set()

    for path, page in pages.items():
        page_url = BASE_URL + path.relative_to(SITE).as_posix()
        release_links = page.select("header a.release[href]")
        if len(release_links) != 1 or release_links[0].text.strip() != version:
            raise AssertionError(f"{path}: expected single release link {version}")

        for tag in page.select("[href], [src]"):
            for attr in ("href", "src"):
                if not tag.has_attr(attr):
                    continue
                link = tag[attr]
                if link.startswith(("mailto:", "javascript:")):
                    continue
                url = urlsplit(urljoin(page_url, link))
                if url.netloc != urlsplit(BASE_URL).netloc:
                    continue
                if not url.path.startswith("/isocline/"):
                    raise AssertionError(f"{path}: local link outside /isocline/: {link}")
                dest = (SITE / unquote(url.path.removeprefix("/isocline/"))).resolve()
                if dest.is_dir():
                    dest /= "index.html"
                if not dest.is_relative_to(SITE) or not dest.is_file():
                    raise AssertionError(f"{path}: broken local link: {link}")
                if url.fragment and dest in pages:
                    if unquote(url.fragment) not in ids[dest]:
                        raise AssertionError(f"{path}: broken fragment anchor: {link}")
                targets.add((dest, url.fragment))

    home = pages[SITE / "index.html"]
    canonical = home.select_one('link[rel="canonical"]')
    if not canonical or canonical["href"] != BASE_URL:
        raise AssertionError(f"Unexpected home canonical URL: {canonical}")

    # Verify every public ic_* function in isocline.h is documented and searchable.
    header_text = HEADER.read_text(encoding="utf-8")
    expected_funcs = sorted(
        set(
            re.findall(
                r"^(?:const\s+)?(?:char|void|bool|long|int|size_t|unsigned\s+long|ic_[A-Za-z0-9_]+)\s*\*?\s*(ic_[A-Za-z0-9_]+)\s*\(",
                header_text,
                re.M,
            )
        )
    )
    if len(expected_funcs) < 100:
        raise AssertionError(f"Expected >= 100 public ic_* functions, found {len(expected_funcs)}")

    api_page = pages[SITE / "reference/api/index.html"]
    api_article = api_page.article
    if "```" in api_article.text:
        raise AssertionError("Unrendered Markdown fence detected in reference/api/")

    api_ids = ids[SITE / "reference/api/index.html"]
    missing_docs = [fn for fn in expected_funcs if fn.lower() not in api_ids]
    if missing_docs:
        raise AssertionError(f"Public functions missing from reference/api/: {missing_docs[:10]}")

    search_index = json.loads((SITE / "search/search_index.json").read_text(encoding="utf-8"))
    locations = {doc["location"] for doc in search_index["docs"]}
    missing_search = [
        fn for fn in expected_funcs if f"reference/api/#{fn.lower()}" not in locations
    ]
    if missing_search:
        raise AssertionError(f"Public functions missing from search index: {missing_search[:10]}")

    keycodes_article = pages[SITE / "reference/keycodes/index.html"].article
    if "```" in keycodes_article.text:
        raise AssertionError("Unrendered Markdown fence detected in reference/keycodes/")
    if "IC_KEY_ACTION_RUNOFF" not in keycodes_article.text:
        raise AssertionError("IC_KEY_ACTION_RUNOFF missing from reference/keycodes/")

    print(
        f"Verified {len(pages)} pages, {len(targets)} local destinations, and "
        f"{len(expected_funcs)} searchable C API functions."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
