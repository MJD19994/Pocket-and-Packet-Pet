// ============================================================================
//  findings_page.h - the web page behind Toolbox > Fix-it page
//  It loads nothing from the internet. Everything it shows comes from
//  findings.h as JSON, and goes on the page as text, never as HTML, because
//  network names can be set by anyone nearby.
//  Each port in lab.h and each alert in air.h needs an entry in FIX or ALERT
//  below. test/test_logic.cpp checks that none is missing.
// ============================================================================
#pragma once

namespace findings {
static const char PAGE[] = R"html(<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>Packet Pet</title>
<style>
:root{--bg:#0c101a;--panel:#181f2e;--line:#303c54;--text:#e2eaf4;--dim:#9aaac4;--green:#4ade94;--amber:#ffb84c;--red:#ff7474;--dark:#0c101a;color-scheme:dark}
@media(prefers-color-scheme:light){:root{--bg:#eee8da;--panel:#fbf8f0;--line:#c9bfa8;--text:#2c2824;--dim:#665d50;--green:#14704a;--amber:#8f5200;--red:#b82626;--dark:#fbf8f0;color-scheme:light}}
*{box-sizing:border-box;min-width:0}
[hidden]{display:none!important}
body{margin:0;background:var(--bg);color:var(--text);font:16px/1.5 system-ui,sans-serif;overflow-wrap:break-word}
main,header>div,nav>div{max-width:820px;margin:auto;padding:0 16px}
main{padding-bottom:64px}
h1{font-size:28px;line-height:1.15;margin:0;text-wrap:balance}h2{font-size:20px;margin:28px 0 4px}h3{font-size:16px;margin:16px 0 4px}
p{margin:6px 0}small,.dim{color:var(--dim);font-size:14px}
button,input{font:inherit;color:inherit;border-radius:8px;border:1px solid var(--line);background:var(--bg);min-height:44px;padding:8px 14px}
button{cursor:pointer}button:hover{border-color:var(--dim)}button:disabled{opacity:.55;cursor:default}
:focus-visible{outline:3px solid var(--green);outline-offset:2px}
.go{background:var(--green);color:var(--dark);border-color:var(--green);font-weight:600}
code{font:14px/1.5 ui-monospace,Menlo,Consolas,monospace;background:var(--bg);border:1px solid var(--line);border-radius:6px;padding:8px 10px;display:block;user-select:all;overflow-wrap:anywhere;margin:4px 0}
header{background:var(--panel)}
header>div{display:flex;align-items:center;gap:18px;padding-top:20px;padding-bottom:20px}
canvas{width:120px;height:120px;image-rendering:pixelated;flex:none}
.grade{width:76px;height:76px;border-radius:14px;color:var(--dark);font:700 48px/76px system-ui,sans-serif;text-align:center;flex:none;margin-left:auto}
nav{position:sticky;top:0;background:var(--panel);border-bottom:1px solid var(--line);z-index:1}
nav>div{display:flex;gap:4px;padding:0 10px}
nav button{border:0;border-radius:0;background:none;flex:1;padding:10px 4px;color:var(--dim);border-bottom:3px solid transparent}
nav button[aria-current=page]{color:var(--text);border-color:var(--green);font-weight:600}
details{background:var(--panel);border-radius:12px;margin:10px 0}
summary{padding:14px 16px;cursor:pointer;display:flex;gap:12px;align-items:center;list-style:none;border-radius:12px}
summary::-webkit-details-marker{display:none}
summary>span:first-child{flex:1}summary b{display:block}
summary::after{content:'';width:9px;height:9px;border:solid var(--dim);border-width:0 2px 2px 0;transform:rotate(45deg);flex:none;margin:0 4px 4px}
details[open]>summary::after{transform:rotate(-135deg);margin:4px 4px 0}
.in{padding:0 16px 16px}
.tag{font-size:14px;font-weight:600;white-space:nowrap}.r2{color:var(--red)}.r1{color:var(--amber)}.r0{color:var(--green)}
ol{margin:4px 0;padding-left:22px}li{margin:4px 0}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center;padding:12px 0;border-top:1px solid var(--line)}
.row>div:first-child{flex:1 1 190px}.row b{display:block}
.note{flex-basis:100%;margin:0}
form{display:flex;flex-wrap:wrap;gap:8px;margin:8px 0}form input{flex:1 1 170px}
.list{background:var(--panel);border-radius:12px;padding:0 16px;margin:10px 0}.list>.row:first-child{border:0}
#pin{max-width:360px;margin:12vh auto;padding:0 16px;text-align:center}#pin canvas{width:160px;height:160px}#pin form{justify-content:center}#code{font-size:28px;letter-spacing:.25em;text-align:center;flex-basis:100%}#pin .go{flex:1}
#say{position:fixed;left:16px;right:16px;bottom:16px;max-width:520px;margin:auto;background:var(--text);color:var(--bg);border-radius:10px;padding:12px 16px;z-index:2}
textarea{width:100%;height:46vh;font:13px/1.45 ui-monospace,Menlo,Consolas,monospace;background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:8px;padding:10px}
dialog{background:var(--panel);color:var(--text);border:1px solid var(--line);border-radius:14px;width:min(680px,calc(100vw - 24px));padding:18px}dialog::backdrop{background:#000a}
@media(max-width:480px){canvas{width:80px;height:80px}h1{font-size:23px}.grade{width:60px;height:60px;font-size:38px;line-height:60px}header>div{gap:12px}}
</style>
<section id=pin hidden><h1>Packet Pet</h1><p>Type the PIN from the pet's screen.</p>
<form id=pinform><input id=code aria-label=PIN inputmode=numeric autocomplete=one-time-code maxlength=7 required><button class=go>Open</button></form><p id=pinmsg role=status></p></section>
<div id=app hidden>
<header><div><canvas id=pet width=40 height=40 aria-hidden=true></canvas><div><h1 id=head></h1><p id=sub class=dim></p></div><div class=grade id=grade></div></div></header>
<nav aria-label=Sections><div id=tabs></div></nav>
<main id=main></main></div>
<dialog id=report aria-labelledby=rt><h2 id=rt style=margin-top:0>Report</h2><p class=dim>It lists your devices and their weak spots, so think about who you share it with.</p><textarea id=text readonly aria-label='Report text'></textarea><div class=row style=border:0><button class=go id=save>Download</button><button id=shut>Close</button></div></dialog>
<dialog id=keep aria-labelledby=kt><h2 id=kt style=margin-top:0>Back up your pet</h2><p>Saves a small file with your pet, its bits, hats, badges and alert log. Your WiFi details and device names are not in it.</p><div class=row style=border:0><button class=go id=backup>Download a backup</button></div>
<h3>Restore</h3><p id=now></p><input type=file id=file accept=.txt,text/plain aria-label='Backup file' style=width:100%><p id=keepmsg role=status></p><div class=row style=border:0><button id=restore disabled>Restore this file</button><button id=shut2>Close</button></div></dialog>
<div id=say role=status hidden></div>
<script>
'use strict';
const $ = id => document.getElementById(id);
// why it matters, what to do, a way to test it (IP is filled in), and when it is fine to leave it
const FIX = {
21: {why: 'FTP sends names, passwords and files in the clear, so other devices on your WiFi may be able to read them.', do: ['If you do not use it, turn FTP off in the device\'s settings. It is common on NAS boxes, printers and cameras.', 'If you do, switch to SFTP or FTPS.', 'Change any password you have used over FTP.'], test: ['See if it lets anyone in. If a file list appears, it does:', 'curl ftp://IP/'], ok: 'It is a printer or an old device that offers nothing private and cannot turn it off.'},
22: {why: 'SSH is encrypted, so an open port is normal. The risk is a weak or default password.', do: ['Make sure no account still has its default password.', 'Better: sign in with keys. Once your key works, set PasswordAuthentication no in the SSH server\'s settings.'], test: ['See which ways to sign in it offers. "password" in the answer means that passwords are still allowed:', 'ssh -o PreferredAuthentications=none nobody@IP'], ok: 'You know the device, and it has a strong password or uses keys.'},
23: {why: 'Telnet sends everything in the clear, including the password. Malware that takes over cameras and routers looks for it first.', do: ['Turn Telnet off in the device\'s settings, and use SSH if it has it.', 'If there is no setting, update the firmware.', 'If it is still there, put the device on a guest network, or replace it.'], test: ['Look at what answers. Close it without signing in:', 'telnet IP'], ok: 'It is lab gear on a network of its own.'},
80: {why: 'This device has a web page. That is normal for routers, printers and smart home gear. The risk is a default login, or none at all.', do: ['Open the page and see what it is.', 'If it shows settings without a login, set a password.', 'If it still has the login from its label or manual, change it.', 'Install any firmware update it offers.'], open: 'http://IP/', ok: 'It asks for a password that you chose, or it has nothing worth protecting.'},
139: {why: 'This is the older way of sharing files on Windows. Nearly nothing needs it today.', do: ['On Windows, open the network adapter\'s properties, then Internet Protocol Version 4 > Advanced > WINS, and choose Disable NetBIOS over TCP/IP.', 'On a NAS, set the lowest SMB version to SMB2 or SMB3.'], ok: 'An old device still needs it, and its shares have a password.'},
445: {why: 'This device shares files or a printer. The risk is a share that opens without a password.', do: ['Check each share: who can open it, and who can change files?', 'Turn off guest or "everyone" access.', 'Turn off SMB1 if the device still has it.'], test: ['List what can be seen without a password (needs smbclient):', 'smbclient -N -L //IP'], ok: 'Every share asks for a login, or holds only things that anyone at home may see.'},
554: {why: 'A camera or video recorder offers its live picture here. Without a password, anyone on your WiFi may be able to watch.', do: ['Set a strong camera password in its app or web page.', 'Turn RTSP off if you only use the camera\'s own app.', 'Install firmware updates.'], test: ['Open this address in VLC (Media > Open Network Stream). The path after the address differs per camera. It should ask for a password:', 'rtsp://IP:554/'], ok: 'It asks for a password that you chose.'},
1883: {why: 'MQTT carries messages between smart home devices. Without a login, anyone on your WiFi can read them, and may be able to switch things.', do: ['Run the test below first. The pet only sees that the port is open, so yours may have a login already.', 'Home Assistant\'s own Mosquitto broker always asks for a login, so there is nothing to fix there.', 'For Mosquitto you run yourself, make a password with: mosquitto_passwd -c /etc/mosquitto/password_file yourname', 'Then put these two lines in mosquitto.conf and restart it: allow_anonymous false and password_file /etc/mosquitto/password_file', 'Give your devices the new login. They stop working until you do.'], test: ['With a login in place, this says "not authorised". If it prints messages, anyone can read them. It waits 10 seconds:', 'mosquitto_sub -h IP -t "#" -v -W 10'], ok: 'The test says "not authorised". The port stays open after you add a login, so mark it here.'},
3306: {why: 'A MySQL or MariaDB database that other devices can reach. It usually only needs to talk to the computer it runs on.', do: ['If only programs on the same computer use it, set bind-address = 127.0.0.1 and restart it.', 'If others need it, let only their addresses through the firewall, and give each program its own user.', 'In Docker, publish the port as 127.0.0.1:3306:3306, or not at all.'], test: ['From another computer, this should be refused:', 'mysql -h IP -u root'], ok: 'Another computer needs it, and every user has a strong password.'},
3389: {why: 'Remote Desktop gives full control of a Windows PC to anyone with the password.', do: ['If you do not use it: Settings > System > Remote Desktop > Off.', 'If you do, keep Network Level Authentication on and use a strong password.', 'Never forward this port on your router. Use a VPN to reach it from outside.'], ok: 'You use it, with a strong password, and the router does not forward it.'},
5432: {why: 'A PostgreSQL database that other devices can reach. It usually only needs to talk to the computer it runs on.', do: ['If only programs on the same computer use it, set listen_addresses = \'localhost\' in postgresql.conf and restart it.', 'If others need it, allow only their addresses in pg_hba.conf, with scram-sha-256 and never trust.', 'In Docker, publish the port as 127.0.0.1:5432:5432, or not at all.'], test: ['This should ask for a password or be refused:', 'psql -h IP -U postgres'], ok: 'Another computer needs it, and every user has a strong password.'},
5555: {why: 'Android\'s debugging door. Whoever gets through can install apps and control the device. It is often left on after installing apps on a TV stick.', do: ['On the TV or stick, open the developer options in the settings and turn off ADB debugging or USB debugging.', 'Restart the device and check again here.', 'If you never turned it on, look for apps you do not know, or reset the device.'], test: ['See if it lets you in without asking. "device" means yes, "unauthorized" means it asks on its screen first:', 'adb connect IP:5555 && adb devices'], ok: 'You use it, for example with Home Assistant, and it asks before it lets a new computer in.'},
5900: {why: 'VNC shows and controls a screen from afar. Many versions have weak passwords and no encryption.', do: ['If you do not use it, turn it off. On a Mac it is Screen Sharing, under Settings > General > Sharing.', 'If you do, set a long password, and turn on encryption if it has it.', 'Best: let it listen only on the computer itself, and reach it through SSH or a VPN.'], ok: 'You use it, and it has a strong password.'},
6379: {why: 'Redis often runs without a password. Whoever reaches it can read and change its data, and may be able to take over the computer.', do: ['If only programs on the same computer use it, set bind 127.0.0.1 -::1 in redis.conf and restart it.', 'If others need it, set a long password with requirepass, and give it to your programs.', 'In Docker, publish the port as 127.0.0.1:6379:6379, or not at all.'], test: ['This should answer NOAUTH or DENIED. PONG means that it is wide open:', 'redis-cli -h IP ping'], ok: 'The test says NOAUTH or DENIED.'},
8080: {why: 'A second web page, often the settings of a router, camera or home server.', do: ['Open the page and see what it is.', 'Give it a password of your own, or turn it off if you do not use it.', 'Install any update it offers.'], open: 'http://IP:8080/', ok: 'It asks for a password that you chose, or it has nothing worth protecting.'}};
const AIR = [
{name: 'Your WiFi has weak or no encryption', risk: 2, why: 'With no password, WEP or the first WPA, someone nearby can get in or read what is sent.', do: ['Open your router\'s settings, usually at its address in Devices.', 'Set the security to WPA3, or WPA2/WPA3 if older devices need it.', 'Choose a long new password, and join your devices again.'], ok: 'It is a guest network, open on purpose, and kept apart from your own devices.'},
{name: 'WPS is on', risk: 1, why: 'WPS joins devices with a button or a PIN. On some routers the PIN can be guessed, and that gives away your WiFi password.', do: ['Open your router\'s settings and turn WPS off, or at least its PIN.', 'Look here again a minute later: the pet hears it from your router.'], ok: 'Your router only offers the push button, not the PIN.'},
{name: 'Your devices can be kicked off the WiFi', risk: 1, why: 'Your router does not offer protected management frames (PMF), so someone nearby can fake a "goodbye" and cut devices off.', do: ['Look for PMF, 802.11w or "management frame protection" in your router\'s WiFi settings and set it to optional or required.', 'WPA3 always has it, so switching to WPA2/WPA3 does the same.', 'Old smart plugs may refuse to join when it is required. Optional is fine for them.'], ok: 'Your router has no such setting. It is a nuisance, not a way in.'}];
const ALERT = {
1: ['Someone may be kicking devices off a WiFi network. A busy or broken access point can look the same.', ['Did your WiFi drop out at that time?', 'If it was your network and it keeps happening, turn on WPA3 or PMF in your router. See the Fix list.']],
2: ['A network used your WiFi\'s name with weaker security than yours. That is how a fake copy looks.', ['Do not type your WiFi password anywhere if a page suddenly asks for it.', 'Did you add a router, mesh point or guest network? Then this is fine.', 'If not, use Toolbox > Find a signal on the pet to walk towards it.']],
3: ['An access point that the pet had not met used your WiFi\'s name.', ['Did you add or replace a router, repeater or mesh point? Then this is fine.', 'If not, use Toolbox > Find a signal on the pet to walk towards it.']],
4: ['A device on your WiFi tried a port on the pet where nothing should ever knock. Something is looking around.', ['Find that address in Devices. Do you know it?', 'It is fine if you ran a scan yourself, or your antivirus or router did.', 'If not, take the device off the WiFi, update it, and scan it for malware.']],
5: ['Many new networks appeared within seconds. Someone nearby is probably making them up.', ['It clutters the list of networks but does not touch yours.', 'Nothing to fix.']],
6: ['One box answered to many network names. It may be trying to make phones join it.', ['On your phone and laptop, forget open networks from cafes, hotels and airports.', 'Turn off joining open networks by itself.']],
7: ['Someone\'s WiFi pet was nearby. It collects the greetings that devices send when they join, to guess passwords later.', ['A long WiFi password, or WPA3, beats it.', 'If yours is short or a common phrase, change it.']],
8: ['The hardware address of your router changed. Another machine may be standing in between.', ['Did you get a new router or change its settings? Then this is fine.', 'If not, take strange devices off the WiFi and restart the router.', 'Until you know, avoid signing in to anything important on this WiFi.']],
9: ['A device joined that the pet had never met. Phones often use a made-up address, so a known phone can look new.', ['Find the address in Devices. If you know it, give it a name.', 'If nobody at home knows it, change your WiFi password.']],
10: ['A tracker away from its owner stayed near you while you moved.', ['Check your bag, coat and car. Toolbox > Tag watch on the pet helps you walk to it.', 'Apple and Google phones can also look for unknown trackers and make them play a sound.', 'If you feel unsafe, go somewhere public and call the police.']],
11: ['A Flipper Zero, a gadget for radio tinkering, had its Bluetooth on nearby.', ['Mostly it is a curious person.', 'Say no to Bluetooth pop-ups that you did not ask for.']]};
const SEC = ['Open', 'WEP', 'WPA', 'WPA2', 'WPA2/WPA3', 'WPA3', 'Open, encrypted', 'Work login'], RISK = ['Fine', 'Look at it', 'Fix it'];
let S = null, saved = '', tab = 'fix', editing = '', sure = '', wait = 0, open = new Set();

function el(tag, more, ...kids) {
  const e = document.createElement(tag);
  for (const k in more || {}) if (k in e) e[k] = more[k]; else e.setAttribute(k, more[k]);
  e.append(...kids.flat(9).filter(x => x !== null && x !== undefined && x !== false)); return e;
}
const num = (n, one, many) => n + ' ' + (n === 1 ? one : many);
function say(t) { const s = $('say'); s.textContent = t; s.hidden = !t; clearTimeout(say.t); say.t = setTimeout(() => s.hidden = true, 6000); }
// The pet's clock is in local time already, so it is read back without a time zone.
function when(t, date) {
  if (!t) return 'time not known';
  const f = (x, o) => new Date(x * 1000).toLocaleString([], {timeZone: 'UTC', ...o}), day = Math.floor(S.now / 86400) - Math.floor(t / 86400), clock = f(t, {hour: 'numeric', minute: '2-digit'});
  return date || !S.now || day < 0 || day > 1 ? f(t, {day: 'numeric', month: 'short'}) + ', ' + clock : (day ? 'yesterday, ' : 'today, ') + clock;
}
const title = d => d.name || d.ip, by = id => S.devices.find(d => d.id === id);
const about = d => [d.name && d.ip, d.router && 'router', 'checked ' + when(d.checked || S.last)].filter(Boolean).join(', ');

async function call(path, body) {
  try {
    const r = await fetch(path, body ? {method: 'POST', headers: {'X-Pet': '1', 'Content-Type': 'application/x-www-form-urlencoded'}, body: new URLSearchParams(body)} : {cache: 'no-store'});
    if (r.status === 401) { locked(); return null; }
    if (!r.ok) { say(await r.text()); return null; }
    return await r.json();
  } catch (e) { say('No answer from the pet. Is its Fix-it page still open?'); return null; }
}
function locked() { clearTimeout(wait); wait = 0; S = null; $('app').hidden = true; $('pin').hidden = false; for (const d of ['report', 'keep']) if ($(d).open) $(d).close(); $('code').focus(); }
async function load() { const s = await call('/state'); if (s) got(s); }
function got(s) {
  const was = S && S.check; S = s; $('pin').hidden = true; $('app').hidden = false; clearTimeout(wait); wait = 0;
  if (s.check.state === 1) wait = setTimeout(load, 700);
  else if (was && was.state === 1) {
    const d = by(s.check.id), n = d ? title(d) : 'It';
    say(s.check.state === 3 ? n + ' did not answer. It may be asleep or switched off, so nothing was changed.' : s.check.state === 4 ? 'Another device has that address now. Run a Checkup on the pet to find ' + n + ' again.'
      : s.check.closed ? n + ': ' + num(s.check.closed, 'port no longer answers.', 'ports no longer answer.') : n + ': the same ports still answer.');
  }
  draw();
}
async function act(body, done) { const s = await call('/do', body); if (s) { got(s); if (done) say(done); } return !!s; }

function problems() {
  const out = S.services.map(([port, name, risk], bit) => ({key: 'p' + port, port, bit, name, risk, ...FIX[port], on: S.devices.filter(d => d.open >> bit & 1)})).filter(p => p.on.length);
  return out.sort((a, b) => b.risk - a.risk || b.on.length - a.on.length);
}
function airProblems() { const w = S.wifi; return w.seen ? AIR.map((a, bit) => ({...a, key: 'a' + bit, bit, fine: w.fine >> bit & 1})).filter((a, i) => [w.sec < 3, w.wps, !w.pmf][i]) : []; }

function help(p, ip) {
  const fill = t => t.split('IP').join(ip);
  return [el('p', {}, p.why), el('h3', {}, 'What to do'), el('ol', {}, p.do.map(t => el('li', {}, t))),
    p.test && el('h3', {}, 'Test it from a computer'), p.test && el('p', {}, p.test[0]), p.test && el('code', {}, fill(p.test[1])),
    el('h3', {}, 'Fine to leave when'), el('p', {}, p.ok)];
}
function fold(key, name, note, tag, risk, body) {
  const d = el('details', {open: open.has(key)}, el('summary', {}, el('span', {}, el('b', {}, name), el('small', {}, note)), tag && el('span', {className: 'tag r' + risk}, tag)), el('div', {className: 'in'}, body));
  d.ontoggle = () => d.open ? open.add(key) : open.delete(key); return d;
}
function deviceRow(d, p) {
  const busy = S.check.state === 1, me = busy && S.check.id === d.id, fine = d.fine >> p.bit & 1;
  return el('div', {className: 'row'}, el('div', {}, el('b', {}, title(d)), el('small', {}, about(d))),
    p.open && el('a', {href: p.open.replace('IP', d.ip), target: '_blank', rel: 'noopener noreferrer', style: 'color:inherit;padding:10px'}, 'Open its page'),
    el('button', {disabled: busy, onclick: () => act({what: 'check', id: d.id})}, me ? 'Checking...' : 'Check again'),
    el('button', {onclick: () => act({what: 'fine', id: d.id, bit: p.bit, on: fine ? 0 : 1}, fine ? 'Back on the list.' : 'Marked as checked. It no longer counts in the grade.')}, fine ? 'Put it back' : 'Checked, it\'s fine'));
}

const TABS = {
  fix: ['Fix list', () => {
    const all = problems(), left = [], ok = [];
    for (const p of all) { const a = p.on.filter(d => !(d.fine >> p.bit & 1)), b = p.on.filter(d => d.fine >> p.bit & 1); if (a.length) left.push({...p, on: a}); if (b.length) ok.push({...p, key: 'k' + p.port, on: b}); }
    const card = p => fold(p.key, p.name + ' (port ' + p.port + ')', p.on.length > 3 ? num(p.on.length, 'device', 'devices') : p.on.map(title).join(', '), p.key[0] === 'k' ? 'Checked' : RISK[p.risk], p.key[0] === 'k' ? 0 : p.risk, [help(p, p.on[0].ip), el('h3', {}, p.on.length > 1 ? 'Devices' : 'Device'), p.on.map(d => deviceRow(d, p))]);
    const air = a => fold(a.key, a.name, S.home, a.fine ? 'Checked' : RISK[a.risk], a.fine ? 0 : a.risk, [help(a, ''), el('div', {className: 'row'}, el('button', {onclick: () => act({what: 'fine', id: 'wifi', bit: a.bit, on: a.fine ? 0 : 1})}, a.fine ? 'Put it back' : 'Checked, it\'s fine'))]);
    const w = airProblems(), now = left.filter(p => p.risk), info = left.filter(p => !p.risk), gone = S.devices.filter(d => d.gone);
    const f = S.first, fd = f && by(f.id), fp = f && all.find(p => p.bit === f.bit), more = now.reduce((n, p) => n + p.on.length, 0);
    const first = f && f.done ? el('p', {}, el('b', {}, 'Today\'s fix is done. '), more ? num(more, 'thing', 'things') + ' left on the list, and no hurry.' : '')
      : fd && fp && [el('h2', {}, 'Fix this first'), fold('first', fp.name + ' (port ' + fp.port + ')', title(fd) + ', the pet\'s pick for today', RISK[fp.risk], fp.risk, [help(fp, fd.ip), el('h3', {}, 'Device'), deviceRow(fd, fp)])];
    return [first,
      !S.last && el('p', {}, 'No Checkup yet. Run one on the pet, then open this page again.'),
      now.length ? [el('h2', {}, f && !f.done ? 'The whole list' : 'On your devices'), now.map(card)] : S.last ? el('p', {}, 'Nothing left to fix on your devices. Nice work.') : null,
      el('h2', {}, 'Your WiFi'), !S.wifi.seen ? el('p', {className: 'dim'}, 'Listening for your router. This takes a few seconds.') : w.some(a => !a.fine) ? w.filter(a => !a.fine).map(air) : el('p', {className: 'dim'}, S.home + ' uses ' + SEC[S.wifi.sec] + '. Nothing to fix.'),
      info.length > 0 && [el('h2', {}, 'Good to know'), info.map(card)],
      (ok.length > 0 || w.some(a => a.fine)) && [el('h2', {}, 'Checked by you'), ok.map(card), w.filter(a => a.fine).map(air)],
      gone.length > 0 && [el('h2', {}, 'No longer open'), el('div', {className: 'list'}, gone.map(d => el('div', {className: 'row'}, el('div', {}, el('b', {}, title(d)), el('small', {}, S.services.filter((s, i) => d.gone >> i & 1).map(s => s[1]).join(', ') + ', checked ' + when(d.checked))))))]];
  }, () => problems().filter(p => p.risk).reduce((n, p) => n + p.on.filter(d => !(d.fine >> p.bit & 1)).length, 0) + airProblems().filter(a => !a.fine).length],
  devices: ['Devices', () => {
    const order = [...S.devices].sort((a, b) => a.num - b.num);
    return [el('p', {className: 'dim'}, S.devices.length ? 'Names stay on the pet, and show on its screen too. It remembers up to 48 devices, so forget the ones that are gone.' : 'None yet. Run a Checkup on the pet.'),
      S.devices.length > 0 && el('div', {className: 'list'}, order.map(d => {
        const ports = S.services.filter((s, i) => d.open >> i & 1).map(s => s[1]).join(', '), busy = S.check.state === 1;
        const row = el('div', {className: 'row'}, el('div', {}, el('b', {}, title(d)), el('small', {}, about(d)), el('br'), el('small', {}, d.id.match(/../g).join(':').toUpperCase() + (d.priv ? ' (made-up address, as phones do)' : '')), el('br'), el('small', {}, ports ? 'Open: ' + ports : 'Nothing open on the pet\'s list')));
        if (editing === d.id) {
          const i = el('input', {id: 'name', value: d.name, maxLength: 24, placeholder: 'Such as Living room TV', 'aria-label': 'Name for ' + d.ip});
          row.append(el('form', {className: 'note', onsubmit: e => { e.preventDefault(); editing = ''; act({what: 'name', id: d.id, name: i.value}); }}, i, el('button', {className: 'go'}, 'Save'), el('button', {type: 'button', onclick: () => { editing = ''; draw(); }}, 'Cancel')));
        } else if (sure === d.id) row.append(el('p', {className: 'note'}, 'Forget its name, its marks and what was found? If it is still on your WiFi, Guard will report it as new.'), el('button', {onclick: () => { sure = ''; act({what: 'forget', id: d.id}, 'Forgotten.'); }}, 'Yes, forget it'), el('button', {onclick: () => { sure = ''; draw(); }}, 'Keep it'));
        else row.append(el('button', {onclick: () => { editing = d.id; sure = ''; draw(); $('name').focus(); }}, d.name ? 'Rename' : 'Name it'), el('button', {disabled: busy, onclick: () => act({what: 'check', id: d.id})}, busy && S.check.id === d.id ? 'Checking...' : 'Check again'), el('button', {onclick: () => { sure = d.id; editing = ''; draw(); }}, 'Forget'));
        return row;
      }))];
  }],
  alerts: ['Alerts', () => {
    const left = S.alerts.filter(a => !a.done), done = S.alerts.filter(a => a.done);
    const card = a => { const t = ALERT[a.kind] || ['', []]; return fold('n' + a.n, a.title, a.text + ', ' + when(a.when), a.done ? 'Done' : '', 0, [el('p', {}, t[0]), el('h3', {}, 'What to do'), el('ol', {}, t[1].map(x => el('li', {}, x))), el('div', {className: 'row'}, el('button', {onclick: () => act({what: 'done', id: a.n, on: a.done ? 0 : 1})}, a.done ? 'Put it back' : 'Done'))]); };
    return [el('p', {className: 'dim'}, S.alerts.length ? 'What Guard and Tag watch noticed. The pet keeps the last 24.' : 'Nothing has happened. Put the pet on Guard, and what it notices appears here.'), left.map(card), done.length > 0 && [el('h2', {}, 'Done'), done.map(card)]];
  }, () => S.alerts.filter(a => !a.done).length],
  air: ['Nearby', () => [el('p', {className: 'dim'}, S.nets.length ? 'Networks from the last Scout, strongest first. Most belong to your neighbors, so there is nothing for you to fix here.' : 'Nothing yet. Scout with the pet first, then open this page. The list is gone when the pet is switched off.'),
    S.nets.length > 0 && el('div', {className: 'list'}, S.nets.map(n => el('div', {className: 'row'}, el('div', {}, el('b', {}, n.name || '(hidden name)'), el('small', {}, 'channel ' + n.ch + ', ' + n.rssi + ' dBm' + (n.wps ? ', WPS on' : ''))), n.home > 0 && el('span', {className: 'tag r0'}, 'Yours'), el('span', {className: 'tag r' + (n.sec < 2 ? 2 : n.sec === 2 ? 1 : 0)}, SEC[n.sec]))))]]};

function pet() {
  const c = $('pet').getContext('2d'); c.clearRect(0, 0, 40, 40);
  for (let i = 0; i < S.pet.art.length; i++) { const v = S.pet.art[i]; if (v !== '0') { c.fillStyle = S.pet.colors[v - 1]; c.fillRect(i % 40, i / 40 | 0, 1, 1); } }
}
function draw() {
  const y = scrollY, at = document.activeElement && document.activeElement.id, typed = $('name') && $('name').value;
  pet(); const g = S.grade; $('grade').textContent = S.last ? g : '?'; $('grade').style.background = 'var(--' + (!S.last ? 'dim' : g < 'C' ? 'green' : g === 'C' ? 'amber' : 'red') + ')'; $('grade').ariaLabel = 'Grade ' + g;
  $('head').textContent = !S.last ? 'Run a Checkup first' : S.red ? S.red + ' to fix, ' + S.yellow + ' to look at' : S.yellow ? S.yellow + ' to look at' : 'All good';
  $('sub').textContent = S.home + ', ' + num(S.devices.length, 'device', 'devices') + (S.last ? '. Last Checkup ' + when(S.last) : '');
  $('tabs').replaceChildren(...Object.entries(TABS).map(([k, t]) => { const n = t[2] ? t[2]() : 0, b = el('button', {id: 'tab-' + k, onclick: () => { tab = k; draw(); scrollTo(0, 0); }}, t[0] + (n ? ' ' + n : '')); if (k === tab) b.setAttribute('aria-current', 'page'); return b; }));
  const parts = [TABS[tab][1]()].flat(9).filter(Boolean); $('main').replaceChildren(...parts, el('div', {className: 'row', style: 'border:0;margin-top:20px'}, el('button', {onclick: () => { $('text').value = report(); $('report').showModal(); }}, 'Make a report'), el('button', {onclick: () => { $('now').textContent = 'This replaces the pet on the board now, ' + S.pet.name + ' at level ' + S.pet.level + '. Back it up first if you may want it back.'; $('keepmsg').textContent = ''; $('file').value = ''; $('restore').disabled = true; $('keep').showModal(); }}, 'Back up or restore'), el('button', {onclick: load}, 'Refresh')));
  if (typed !== undefined && $('name')) $('name').value = typed;
  if (at && $(at)) $(at).focus(); scrollTo(0, y);
}
function report() {
  const out = ['Packet Pet report', 'Made: ' + when(S.now, true), 'Network: ' + S.home, S.last ? 'Grade ' + S.grade + ': ' + S.red + ' to fix, ' + S.yellow + ' to look at. Last Checkup ' + when(S.last, true) : 'No Checkup yet', ''];
  const put = (t, l) => { if (l.length) out.push(t, ...l.map(x => '  ' + x), ''); }, line = (p, d) => p.name + ' (' + p.port + '): ' + title(d) + (d.name ? ', ' + d.ip : ''), all = problems();
  for (const r of [2, 1, 0]) put(['OPEN, USUALLY FINE', 'TO LOOK AT', 'TO FIX'][r], all.filter(p => p.risk === r).flatMap(p => p.on.filter(d => !(d.fine >> p.bit & 1)).map(d => line(p, d))));
  put('CHECKED BY YOU', all.flatMap(p => p.on.filter(d => d.fine >> p.bit & 1).map(d => line(p, d))));
  put('YOUR WIFI', S.wifi.seen ? [SEC[S.wifi.sec], ...airProblems().map(a => a.name + (a.fine ? ' (checked by you)' : ''))] : []);
  put('CHECKUPS', S.past.map(p => when(p.when, true) + ': ' + p.grade + ', ' + num(p.hosts, 'device', 'devices') + ', ' + p.red + ' to fix, ' + p.yellow + ' to look at'));
  put('ALERTS', S.alerts.map(a => when(a.when, true) + ': ' + a.title + ', ' + a.text + (a.done ? ' (done)' : '')));
  put('DEVICES', S.devices.map(d => d.ip + '  ' + d.id.match(/../g).join(':') + '  ' + (d.name || '-')));
  return out.join('\n') + 'The pet only looks at which ports answer. It never tries to sign in.\n';
}
function save(text, name) { const a = el('a', {href: URL.createObjectURL(new Blob([text], {type: 'text/plain'})), download: name}); document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 9000); }
$('save').onclick = () => save($('text').value, 'packet-pet-report.txt'); $('shut2').onclick = () => $('keep').close();
$('backup').onclick = async () => {
  try { const r = await fetch('/backup', {cache: 'no-store'}); if (r.status === 401) return locked(); if (!r.ok) throw 0; save(await r.text() + '\n', 'packet-pet-backup.txt'); $('keepmsg').textContent = 'Saved in your downloads.'; } catch (e) { $('keepmsg').textContent = 'No answer from the pet. Is its Fix-it page still open?'; }
};
$('file').onchange = async () => {
  const f = $('file').files[0]; saved = f && f.size < 9999 ? (await f.text()).trim() : ''; const ok = /^load [0-9a-f]+$/i.test(saved);
  $('restore').disabled = !ok; $('keepmsg').textContent = !f || ok ? '' : 'That is not a Packet Pet backup.';
};
$('restore').onclick = async () => { $('restore').disabled = true; const s = await call('/restore', {save: saved}); if (s) { $('keep').close(); got(s); say('Welcome back! Your pet is restored.'); } else $('keepmsg').textContent = 'Nothing was changed.'; }; $('shut').onclick = () => $('report').close();
$('pinform').onsubmit = async e => {
  e.preventDefault(); $('pinmsg').textContent = '';
  try {
    const r = await fetch('/pin', {method: 'POST', headers: {'X-Pet': '1', 'Content-Type': 'application/x-www-form-urlencoded'}, body: new URLSearchParams({pin: $('code').value.replace(/\D/g, '')})});
    $('code').value = ''; if (r.ok) load(); else { $('pinmsg').textContent = await r.text(); $('code').focus(); }
  } catch (x) { $('pinmsg').textContent = 'No answer from the pet. Is its Fix-it page still open?'; }
};
load();
</script>)html";
}  // namespace findings
