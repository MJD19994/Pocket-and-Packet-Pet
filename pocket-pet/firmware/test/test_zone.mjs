// Checks "WiFi time" for every time zone: the rule that the setup page works out, read by zone.h, must give the same offset as the full time zone data.
// Run:  g++ -std=c++17 -O2 -I../src test_zone.cpp -o z && node test_zone.mjs | ./z
import { readFileSync } from "node:fs";
const page = readFileSync(new URL("../src/setup_page.h", import.meta.url), "utf-8"), code = page.slice(page.indexOf("// zone rule: start"), page.indexOf("// zone rule: end"));
const zoneRule = new Function(code + "; return zoneRule;")(), start = Math.floor(Date.now() / 864e5) * 864e5, out = [], unsure = [];
for (const tz of [...Intl.supportedValuesOf("timeZone"), "UTC"]) {
  const { rule, sure } = zoneRule(tz); if (!sure) { unsure.push(tz); continue; }
  const clock = new Intl.DateTimeFormat("en-US", { timeZone: tz, hourCycle: "h23", year: "numeric", month: "numeric", day: "numeric", hour: "numeric", minute: "numeric" });
  const offset = t => { const p = {}; for (const x of clock.formatToParts(t)) p[x.type] = +x.value; return (Date.UTC(p.year, p.month - 1, p.day, p.hour, p.minute) - t) / 6e4; };
  const check = t => out.push(`${rule}|${t / 1000}|${offset(t)}`);
  // Every 5 days for nine years from today, and the minutes around each clock change.
  for (let t = start, was = offset(t); t < start + 9 * 365 * 864e5; t += 5 * 864e5) {
    check(t); const next = offset(t + 5 * 864e5);
    if (next !== was) { let a = t, b = t + 5 * 864e5; while (b - a > 6e4) { const m = a + Math.floor((b - a) / 12e4) * 6e4; if (offset(m) === was) a = m; else b = m; } check(a); check(b); check(a - 36e5); check(b + 36e5); }
    was = next;
  }
}
// The rule may not depend on the day of the year that you set it up.
let drift = 0;
for (const tz of ["America/New_York", "Europe/London", "Australia/Sydney", "America/Santiago", "Africa/Cairo", "Asia/Jerusalem"]) {
  const now = zoneRule(tz).rule; for (let d = 1; d < 366; d++) { const later = zoneRule(tz, start + d * 864e5); if (!later.sure || later.rule !== now) { drift++; console.error(tz, d, later.rule, "was", now); } }
}
console.error(`${unsure.length} zones without a simple rule: ${unsure.join(", ")}`);
process.stdout.write(out.join("\n") + "\n", () => process.exit(unsure.length > 6 || drift ? 1 : 0));
