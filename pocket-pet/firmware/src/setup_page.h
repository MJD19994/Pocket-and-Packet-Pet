// ============================================================================
//  setup_page.h - the page your phone shows to set up "WiFi time". The list of
//  networks on it is in shared/setup_list.h, the same as Packet Pet's.
//  The phone knows every time zone, so it works out the clock-change rule that
//  zone.h uses. The part between the two "zone rule" marks is what
//  test/test_zone.mjs takes out and checks.
// ============================================================================
#pragma once
#include "setup_list.h"

namespace setup_page {
static const char PAGE[] = R"html(<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Pocket Pet</title>
<style>select{font:inherit;width:100%;box-sizing:border-box;padding:11px;margin:4px 0;border-radius:8px;border:1px solid #303c54;background:#181f2e;color:inherit}</style>
)html" SETUP_STYLE R"html(<h1>Pocket Pet</h1>
<p>Lets the pet set its clock over your own WiFi. It joins for a few seconds when you switch it on, and once a night while it stays on, asks a public time server for the time, and turns WiFi off again.</p>
<p>The password is saved encrypted. Someone who gets hold of the pet itself could still work it out, so a guest network is the better choice.</p>
<form method=post action=/save>
)html" SETUP_PICK R"html(<label for=where>Time zone</label><select id=where></select>
<p id=odd></p>
<input type=hidden name=zone id=zone>
<button class=go>Save</button>
</form>
)html" SETUP_SCRIPT R"html(// zone rule: start
function zoneRule(tz, today = Date.now()) {
  const DAY = 864e5, clock = new Intl.DateTimeFormat('en-US', {timeZone: tz, hourCycle: 'h23', year: 'numeric', month: 'numeric', day: 'numeric', hour: 'numeric', minute: 'numeric'});
  const offset = t => { const p = {}; for (const x of clock.formatToParts(t)) p[x.type] = +x.value; return Math.round((Date.UTC(p.year, p.month - 1, p.day, p.hour, p.minute) - Math.floor(t / 6e4) * 6e4) / 6e4); };
  // Every clock change in the eight years from today.
  const start = Math.floor(today / DAY) * DAY, end = start + 8 * 365.25 * DAY, now = offset(today), on = [], off = [];
  for (let t = start, was = offset(t); t < end; t += 7 * DAY) {
    const is = offset(t + 7 * DAY); if (is === was) continue;
    let a = t, b = t + 7 * DAY; while (b - a > 6e4) { const m = a + Math.floor((b - a) / 12e4) * 6e4; if (offset(m) === was) a = m; else b = m; }
    if (b < end) (is > was ? on : off).push({at: b, was, is}); was = is;
  }
  if (!on.length && !off.length) return {rule: '' + now, sure: true};
  // One "nth weekday of the month" that fits all of them, if need be counted from up to three days earlier.
  const fit = list => {
    for (let back = 0; back < 4; back++) {
      const d = list.map(e => { const l = new Date(e.at + e.was * 6e4 - back * DAY), n = l.getUTCDate(); return {m: l.getUTCMonth() + 1, day: l.getUTCDay(), min: l.getUTCHours() * 60 + l.getUTCMinutes() + back * 1440, week: Math.ceil(n / 7), last: n + 7 > new Date(Date.UTC(l.getUTCFullYear(), l.getUTCMonth() + 1, 0)).getUTCDate()}; });
      const same = k => d.every(x => x[k] === d[0][k]); if (!same('m') || !same('day') || !same('min')) continue;
      const week = d.every(x => x.last) ? 5 : same('week') ? d[0].week : 0; if (week) return [d[0].m, week, d[0].day, d[0].min].join(' ');
    }
  };
  if (on.length > 6 && off.length > 6 && Math.abs(on.length - off.length) < 2 && on.every(e => e.was === on[0].was && e.is === on[0].is) && off.every(e => e.was === on[0].is && e.is === on[0].was)) {
    const a = fit(on), b = fit(off); if (a && b) return {rule: [on[0].was, on[0].is, a, b].join(' '), sure: true};
  }
  return {rule: '' + now, sure: false};
}
// zone rule: end
function setZone() {
  let z; try { z = zoneRule($('where').value); } catch (e) { z = {rule: '' + -new Date().getTimezoneOffset(), sure: false}; }
  $('zone').value = z.rule; $('odd').textContent = z.sure ? '' : 'The clock changes here follow no simple rule, so the pet keeps today\'s difference from UTC. Set this up again after a change.';
}
const mine = Intl.DateTimeFormat().resolvedOptions().timeZone || 'UTC', zones = Intl.supportedValuesOf ? Intl.supportedValuesOf('timeZone') : [];
for (const z of zones.includes(mine) ? zones : [mine, ...zones]) $('where').append(new Option(z.replace(/_/g, ' '), z, z === mine, z === mine));
$('where').onchange = setZone; setZone();
)html" SETUP_LIST;
}  // namespace setup_page
