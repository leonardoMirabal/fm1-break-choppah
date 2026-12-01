// The pack builder in Chrome (tests/page_fills.sh): a sample in, cut as a fill, the pack's FILL chunk out and back in.
// No errors on the page.
import puppeteer from "puppeteer-core";

const [url, wavPath] = process.argv.slice(2);
const browser = await puppeteer.launch({ executablePath: process.env.CHROME || "/usr/bin/google-chrome", headless: "new",
  args: ["--no-sandbox", "--autoplay-policy=no-user-gesture-required"] });
const page = await browser.newPage();
const errors = [];
page.on("pageerror", (e) => errors.push(String(e)));
page.on("console", (m) => { if (m.type() === "error" && !/Web MIDI|favicon|fonts\.g|Failed to load resource/.test(m.text())) errors.push(m.text()); });
page.on("response", (r) => { if (r.status() >= 400 && !/\/lib\/|favicon|fonts\.g|\/emu\//.test(r.url())) errors.push(`${r.status()} ${r.url()}`); });
const out = { ok: false };
try {
  await page.goto(url, { waitUntil: "load" });
  await page.waitForFunction(() => window.CHPK && window.BEATS && typeof meta !== "undefined" && meta, { timeout: 20000 });
  const input = await page.$("#file");
  await input.uploadFile(wavPath);
  await page.waitForFunction(() => !document.getElementById("edit").classList.contains("hidden") && typeof made !== "undefined" && made, { timeout: 30000 });
  out.bpm = await page.$eval("#bpm", (e) => +e.value);
  /* the cut, as a break and as a fill: a bar of it */
  await page.click("#add");
  await page.waitForFunction(() => pack.length === 1, { timeout: 10000 });
  await page.select("#fillBeats", "4");
  await page.click("#addFill");
  await page.waitForFunction(() => fills.length === 1, { timeout: 10000 });
  out.list = await page.$$eval("#fillList li", (l) => l.length);
  out.fill = await page.evaluate(() => ({ name: fills[0].name, beats: fills[0].beats, bpm: fills[0].bpm, len: fills[0].len, id: fills[0].id }));
  /* the pack's file, with its FILL chunk, out and back in */
  const f = await page.evaluate(async () => {
    const bytes = await packFile(), p = CHPK.parsePack(bytes);
    const back = Array.from(bytes);
    fills = [];
    takePack(new Uint8Array(back));
    return { n: p.fills.length, name: p.fills[0] && p.fills[0].name, beats: p.fills[0] && p.fills[0].beats,
      len: p.fills[0] && p.fills[0].len, data: p.fills[0] && p.fills[0].data.length, again: fills.length,
      againName: fills[0] && fills[0].name, againBeats: fills[0] && fills[0].beats, size: bytes.length };
  });
  out.file = f;
  out.errors = errors;
  out.ok = errors.length === 0 && out.list === 1 && f.n === 1 && f.beats === 4 && f.data > 0 &&
    f.again === 1 && f.againBeats === 4 && f.againName === out.fill.name;
} catch (e) {
  out.error = String(e);
}
console.log(JSON.stringify(out));
await browser.close();
process.exit(out.ok ? 0 : 1);
