#!/usr/bin/env bash
# Bygger docs/Manual-sv.pdf och docs/Manual-en.pdf från Markdown (pandoc + Chromium via Playwright för Python).
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
for lang in sv en; do
  pandoc "docs/Manual-$lang.md" -s --metadata lang="$lang" \
    -c "$(pwd)/tools/manual.css" --embed-resources -o "$tmp/Manual-$lang.html" \
    --variable pagetitle="SH-812 – manual"
  python3 - "$tmp/Manual-$lang.html" "docs/Manual-$lang.pdf" <<'PY'
import sys, asyncio
from playwright.async_api import async_playwright
async def main(src, out):
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path="/usr/bin/google-chrome") if __import__("os").path.exists("/usr/bin/google-chrome") else await p.chromium.launch()
        pg = await b.new_page()
        await pg.goto("file://" + src)
        await pg.pdf(path=out, format="A4", print_background=True, display_header_footer=True,
                     header_template="<span></span>",
                     footer_template='<div style="font-size:8px;width:100%;text-align:center;color:#888">SH-812 · ijoli instruments · <span class=pageNumber></span></div>',
                     margin={"top": "16mm", "bottom": "18mm", "left": "16mm", "right": "16mm"})
        await b.close()
asyncio.run(main(sys.argv[1], sys.argv[2]))
PY
done
rm -rf "$tmp"
echo "docs/Manual-sv.pdf och docs/Manual-en.pdf klara"
