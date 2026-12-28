// ============================================================================
//  setup_page.h - the WiFi setup page, and the list of networks it offers
//  No Arduino code: test/test_logic.cpp checks the list on a PC.
// ============================================================================
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>
#include <vector>

namespace setup_page {
enum Kind : uint8_t { OPEN, LOCKED, TOO_OLD, WORK };                        // no password, normal, WEP or WPA, needs a user name too
struct Found { std::string name; int rssi; uint8_t kind; };
constexpr size_t MOST = 30;

// Strongest first, and a name with several access points only once.
inline void add(std::vector<Found>& v, const std::string& name, int rssi, uint8_t kind) {
  if (name.empty() || name.size() > 32) return;
  for (size_t i = 0; i < v.size(); i++) if (v[i].name == name) { if (v[i].rssi >= rssi) return; v.erase(v.begin() + i); break; }
  size_t at = 0; while (at < v.size() && v[at].rssi >= rssi) at++;
  v.insert(v.begin() + at, Found{name, rssi, kind}); if (v.size() > MOST) v.pop_back();
}
// A network's name can hold anything, so everything that means something in JSON is escaped.
inline std::string json(const std::vector<Found>& v, bool busy) {
  std::string o = busy ? "{\"busy\":true,\"nets\":[" : "{\"busy\":false,\"nets\":["; char t[48];
  for (size_t i = 0; i < v.size(); i++) {
    o += i ? ",{\"name\":\"" : "{\"name\":\"";
    for (unsigned char c : v[i].name) { if (c < 32 || c == '"' || c == '\\' || c == 127) { snprintf(t, sizeof t, "\\u%04x", c); o += t; } else o += (char)c; }
    int bars = v[i].rssi > -60 ? 4 : v[i].rssi > -70 ? 3 : v[i].rssi > -80 ? 2 : 1; snprintf(t, sizeof t, "\",\"bars\":%d,\"kind\":%d}", bars, v[i].kind); o += t;
  }
  return o + "]}";
}

static const char PAGE[] = R"html(<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Packet Pet</title>
<style>
body{font:16px system-ui;background:#0c101a;color:#e2eaf4;max-width:420px;margin:auto;padding:20px}
input,button{font:inherit;width:100%;box-sizing:border-box;padding:11px;margin:4px 0 16px;border-radius:8px;border:1px solid #303c54;background:#181f2e;color:inherit}
.go{background:#2c9c68;border:0}
#list button{display:flex;gap:10px;align-items:center;text-align:left;margin:0 0 6px}
#list button.on{border-color:#4ade94;background:#1c3a34}
#list span{flex:1;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#list small,#msg{color:#8696b0}
.bars{display:flex;gap:2px;align-items:flex-end}.bars i{width:4px;background:#303c54}.bars i.lit{background:#4ade94}
.row{display:flex;gap:8px}.row button{margin-top:4px}
</style>
<h1>Packet Pet</h1>
<p>Your own WiFi, for Guard and Checkup. The password is saved encrypted. Someone who gets hold of the pet itself could still work it out, so a guest or lab network is the better choice.</p>
<form method=post action=/save>
<b>Tap your network</b> <small>(2.4 GHz only)</small>
<p id=msg role=status>Looking for networks...</p>
<div id=list></div>
<div class=row><button type=button id=again>Scan again</button><button type=button id=type>Type the name</button></div>
<div id=named hidden><label for=ssid>Network name</label><input id=ssid name=ssid maxlength=32 autocapitalize=none autocorrect=off spellcheck=false></div>
<div id=secret><label for=pass>Password</label><input id=pass name=pass type=password minlength=8 maxlength=63></div>
<label for=push>Phone alerts (optional)</label><input id=push name=push maxlength=150 placeholder='https://ntfy.sh/a-long-secret-topic'>
<p>Anyone who knows that address can read the alerts. They hold the alert's name and details, such as a network name or a device address, never a password.</p>
<input type=hidden name=zone id=zone>
<button class=go>Save</button>
</form>
<script>
const $ = id => document.getElementById(id), NOTE = ['no password', '', 'too old, will not join', 'work login, will not join'];
let tries = 0;
$('zone').value = -new Date().getTimezoneOffset();
function typed(show) { $('named').hidden = !show; }
function pick(button, net) {
  for (const b of $('list').children) b.classList.toggle('on', b === button);
  $('ssid').value = net.name; $('msg').textContent = ''; typed(false);
  $('secret').hidden = net.kind === 0; if (net.kind === 0) $('pass').value = ''; else $('pass').focus();
}
function show(nets) {
  $('list').textContent = '';
  for (const net of nets) {
    const b = document.createElement('button'), name = document.createElement('span'), note = document.createElement('small'), bars = document.createElement('div');
    b.type = 'button'; name.textContent = net.name; note.textContent = NOTE[net.kind]; bars.className = 'bars'; b.disabled = net.kind > 1;
    for (let i = 1; i <= 4; i++) { const bar = document.createElement('i'); bar.style.height = i * 4 + 'px'; if (i <= net.bars) bar.className = 'lit'; bars.append(bar); }
    b.append(name, note, bars); b.onclick = () => pick(b, net); if ($('named').hidden && net.name === $('ssid').value) b.className = 'on'; $('list').append(b);
  }
  $('msg').textContent = nets.length ? '' : 'Nothing found. Scan again, or type the name.';
}
// The phone can lose the pet for a moment while it scans, so a failed try is simply repeated.
async function look(again) {
  if (again) { tries = 0; $('again').disabled = true; $('msg').textContent = 'Scanning, about 3 seconds...'; }
  try {
    const got = await (await fetch(again ? '/scan?again=1' : '/scan', {cache: 'no-store'})).json();
    if (!got.busy) { $('again').disabled = false; show(got.nets); return; }
  } catch (e) {}
  if (++tries < 15) setTimeout(look, 1000, false); else { $('again').disabled = false; $('msg').textContent = 'No answer. Is this phone still on the pet\'s network?'; }
}
$('again').onclick = () => look(true);
$('type').onclick = () => { for (const b of $('list').children) b.classList.remove('on'); $('ssid').value = ''; $('secret').hidden = false; typed(true); $('ssid').focus(); };
document.forms[0].onsubmit = e => { if (!$('ssid').value) { e.preventDefault(); $('msg').textContent = 'Tap your network first.'; $('msg').scrollIntoView(); } };
look(false);
</script>)html";
}  // namespace setup_page
