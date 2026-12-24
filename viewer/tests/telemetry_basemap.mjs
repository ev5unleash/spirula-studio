import assert from 'node:assert/strict';

// A drone subtitle log: a short GPS track, built here.
const srt = Array.from({length: 20}, (_, i) => {
  const at = `00:00:${String(i).padStart(2, '0')},000`;
  return `${i + 1}\n${at} --> ${at.slice(0, -3)}500\n`
    + `[latitude: ${(10.25 + i * 1e-4).toFixed(6)}] [longitude: 20.500000] [rel_alt: 1.0 abs_alt: 9.0]\n\n`;
}).join('');

export async function checkTelemetryBasemap(page, origin) {
  const tiles = [];
  await page.route(/^https:\/\/tile\.openstreetmap\.org\//, route => {
    tiles.push(route.request().url());
    return route.fulfill({status: 404, headers: {'Access-Control-Allow-Origin': '*'}});
  });
  const load = async () => {
    await page.locator('#file-input').setInputFiles({name: 'flight.SRT', mimeType: 'text/plain', buffer: Buffer.from(srt)});
    await page.waitForFunction(() => window.__telemetry.state.frame);
    await page.waitForTimeout(500);
  };

  await page.goto(`${origin}/viewer/telemetry.html`);
  await load();
  assert.equal(tiles.length, 0, `${tiles.length} tile requests before a basemap was chosen`);
  assert.equal(await page.locator('#basemap').inputValue(), 'none');
  assert.equal(await page.locator('#credit').textContent(), '');

  const first = page.waitForRequest(/tile\.openstreetmap\.org/);
  await page.locator('#basemap').selectOption('osm');
  await first;
  assert.match(await page.locator('#credit').textContent(), /OpenStreetMap/);

  await page.reload();
  tiles.length = 0;
  await load();
  assert.equal(await page.locator('#basemap').inputValue(), 'none', 'the choice must not outlive the visit');
  assert.equal(tiles.length, 0);
  return 'PASS: no map request until a basemap is selected, and the choice is not kept';
}
