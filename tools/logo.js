// Ritar ijoli-märket (två i, det andra upp och ned) ur shared/assets/ijoli-mark.svg till panelernas bilder. Kör: node tools/logo.js
// Bilden är 129 x 144 med märket i mitten, samma mått som den tidigare loggan, så att panelerna inte behöver ändras.
const { chromium } = require('playwright'), fs = require('fs'), path = require('path');
const A = path.join(__dirname, '../shared/assets/'), svg = fs.readFileSync(A + 'ijoli-mark.svg', 'utf8');
(async () => {
  const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 129, height: 144 } });
  for (const [dir, ink] of [['dark', '#241d16'], ['light', '#ddd3bb']]) {
    await p.setContent(`<style>body{margin:0}svg{width:129px;height:144px;display:block}</style>${svg.replace('#241d16', ink)}`);
    await p.screenshot({ path: A + dir + '/logo_mark.png', omitBackground: true });
  }
  await b.close();
})();
