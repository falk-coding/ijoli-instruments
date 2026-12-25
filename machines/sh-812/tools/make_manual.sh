#!/usr/bin/env bash
# Bygger docs/Manual-sv.pdf och docs/Manual-en.pdf från Markdown (pandoc + Chromium via Playwright).
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
for lang in sv en; do
  pandoc "docs/Manual-$lang.md" -s --metadata lang="$lang" \
    -c "$(pwd)/tools/manual.css" --embed-resources -o "$tmp/Manual-$lang.html" \
    --variable pagetitle="SH-812 – manual"
  node -e '
const {chromium}=require("playwright");(async()=>{const b=await chromium.launch(),p=await b.newPage();await p.goto("file://"+process.argv[1]);
await p.pdf({path:process.argv[2],format:"A4",printBackground:true,displayHeaderFooter:true,headerTemplate:"<span></span>",
footerTemplate:`<div style="font-size:8px;width:100%;text-align:center;color:#888">SH-812 · ijoli instruments · <span class=pageNumber></span></div>`,
margin:{top:"16mm",bottom:"18mm",left:"16mm",right:"16mm"}});await b.close()})()' "$tmp/Manual-$lang.html" "docs/Manual-$lang.pdf"
done
rm -rf "$tmp"
echo "docs/Manual-sv.pdf och docs/Manual-en.pdf klara"
