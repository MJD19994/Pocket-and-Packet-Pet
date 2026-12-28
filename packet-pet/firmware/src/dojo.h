// ============================================================================
//  dojo.h - endless practice questions: ports, number bases, subnets, HTTP,
//  simple encodings, and defence basics. Three answers, one per button.
// ============================================================================
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace dojo {

struct Question { char ask[72]; char opt[3][28]; uint8_t right; const char* why; };

struct Port { uint16_t n; const char* s; const char* why; };
static const Port PORTS[] = {
  {21, "FTP", "FTP sends passwords in clear text"}, {22, "SSH", "Use keys, switch passwords off"}, {23, "Telnet", "No encryption. Replace with SSH"}, {25, "SMTP", "Mail between servers"},
  {53, "DNS", "Names to addresses"}, {80, "HTTP", "Web without encryption"}, {88, "Kerberos", "A sign of a domain controller"}, {110, "POP3", "Old mail pickup, clear text"},
  {123, "NTP", "Time sync, over UDP"}, {143, "IMAP", "Mail, clear text without TLS"}, {161, "SNMP", "Change the 'public' community"}, {389, "LDAP", "Directory lookups"},
  {443, "HTTPS", "Web with TLS"}, {445, "SMB", "File sharing. Never face the internet"}, {514, "Syslog", "Logs, over UDP"}, {636, "LDAPS", "LDAP inside TLS"},
  {1433, "MS SQL", "Microsoft SQL Server"}, {1883, "MQTT", "IoT messages, often no login"}, {3306, "MySQL", "Keep databases off the internet"}, {3389, "RDP", "Put it behind a VPN"},
  {5060, "SIP", "Phone calls"}, {5432, "PostgreSQL", "Keep databases off the internet"}, {5900, "VNC", "Screen sharing, weak passwords"}, {6379, "Redis", "Has no login by default"}};
constexpr int NPORTS = sizeof PORTS / sizeof PORTS[0];

struct Fixed { const char* q; const char* a; const char* x; const char* y; const char* why; };
static const Fixed FACTS[] = {
  {"HTTP 401 means", "Not logged in", "Not found", "Server crashed", "403 is logged in but not allowed"}, {"HTTP 403 means", "Not allowed", "Moved", "Not found", "401 is not logged in"},
  {"HTTP 418 means", "I'm a teapot", "Too many requests", "Gone", "An April Fools' joke from 1998"}, {"HTTP 429 means", "Too many requests", "Bad gateway", "Not allowed", "Rate limiting at work"},
  {"HTTP 301 means", "Moved for good", "Not modified", "Moved for now", "302 is the temporary one"}, {"HTTP 502 means", "Bad gateway", "Timed out", "Not found", "504 is the timeout"},
  {"Best way to store passwords", "Argon2 hash + salt", "SHA-1 hash", "AES encrypted", "Slow and salted beats fast"}, {"A salt stops", "Rainbow tables", "Phishing", "Sniffing", "Same password, different hash"},
  {"SQL injection is fixed by", "Bound parameters", "Hiding errors", "A longer password", "Never build SQL from input"}, {"XSS runs code in the", "Visitor's browser", "Database", "Router", "Escape output, add a CSP"},
  {"CSRF is stopped by", "Anti-forgery tokens", "Long passwords", "A bigger server", "SameSite cookies help too"}, {"WPA3 replaces the PSK with", "SAE", "WEP", "TKIP", "No offline guessing of captures"},
  {"PMF (802.11w) protects", "Management frames", "Passwords", "Web pages", "It blunts deauth attacks"}, {"WPS is risky because of its", "8-digit PIN", "Blue LED", "Channel", "The PIN is checked in two halves"},
  {"Before any pentest you need", "Written permission", "A VPN", "Kali Linux", "Scope and consent come first"}, {"Least privilege means", "Only what is needed", "No admin at all", "Shared accounts", "Fewer rights, smaller blast"},
  {"The C in CIA triad", "Confidentiality", "Control", "Cryptography", "With integrity and availability"}, {"TOTP codes are based on", "Time + a secret", "Your phone number", "Random numbers", "Safer than SMS codes"},
  {"Strongest second factor", "Hardware key", "SMS code", "Email code", "It checks the site's address too"}, {"A honeypot is", "A decoy to watch", "A strong password", "A backup", "Any visitor is suspicious"},
  {"MITRE ATT&CK lists", "Attacker techniques", "Software bugs", "Bad passwords", "CVE lists the bugs"}, {"CVSS 9.8 is", "Critical", "Low", "Medium", "Critical starts at 9.0"},
  {"nmap -sn does", "Host discovery only", "A stealth scan", "Version checks", "No ports are scanned"}, {"chmod 600 lets", "Owner read + write", "Everyone read", "Owner run it", "Right for private keys"},
  {"Private address range", "172.16.0.0/12", "172.0.0.0/8", "192.0.0.0/8", "Also 10/8 and 192.168/16"}, {"A /30 is handy for", "Point-to-point links", "Big offices", "Loopback", "Two usable addresses"},
  {"ARP turns an IP into", "A MAC address", "A name", "A port", "It has no authentication"}, {"3-2-1 backup rule: the 1 is", "One copy off site", "One disk", "One a year", "Three copies, two media"},
  {"SHA-256 output is", "256 bits", "256 bytes", "As long as the input", "64 hex digits"}, {"TLS 1.3 key exchange gives", "Forward secrecy", "Free certificates", "Faster WiFi", "A stolen key cannot open old traffic"},
  {"A passkey cannot be", "Phished", "Deleted", "Backed up", "It only answers the real site"}, {"SMS codes are weak to", "SIM swapping", "Rainbow tables", "Port scans", "An app or a key is stronger"},
  {"A zero-day is a flaw", "With no fix yet", "Found on day one", "In old software only", "Defend in layers"}, {"CVSS 9.8 is", "Critical", "Low", "Medium", "The scale stops at 10"},
  {"DNSSEC protects against", "Forged DNS answers", "Snooping on DNS", "Slow DNS", "DoH and DoT hide the questions"}, {"A canary token is", "A tripwire", "A bird", "A strong password", "Touching it raises the alarm"},
  {"SPF, DKIM, DMARC guard", "Email senders", "WiFi", "Disks", "They stop forged From lines"}, {"Which one is a hash?", "bcrypt", "AES", "Base64", "bcrypt is slow on purpose"},
  {"IoT gadgets belong", "On their own network", "On the office LAN", "On the internet", "One bad bulb should not reach your PC"}, {"First step in an incident", "Contain it", "Wipe everything", "Tweet about it", "Keep evidence, then clean up"},
  {"Traceroute works with", "TTL", "ARP", "DHCP", "Each hop lowers it by one"}, {"HSTS makes browsers", "Insist on HTTPS", "Cache pages", "Block adverts", "It stops downgrade tricks"},
  {"Which is NOT private?", "172.40.1.1", "10.9.8.7", "192.168.4.2", "Private stops at 172.31.x.x"}, {"chmod 600 lets", "Only the owner read", "Everyone read", "The group write", "Right for private keys"}};
// Which one is the trap? The first is always the fake.
static const Fixed PHISH[] = {
  {"Which link is NOT mybank.com?", "mybank.com.pay-id.net", "help.mybank.com", "mybank.com/login", "Read the last part before the first /"}, {"Which link is NOT mybank.com?", "mybank-login.com", "mybank.com/new", "app.mybank.com", "A hyphen makes a different site"},
  {"Which link is NOT mybank.com?", "rnybank.com", "mybank.com", "www.mybank.com", "r and n look like m"}, {"Which link is NOT mybank.com?", "mybank.com@evil.net", "mybank.com/@home", "mybank.com?a=1", "Before the @ is only a user name"},
  {"Which mail smells?", "Pay in 1 hour or else", "Your receipt, no link", "Minutes of Monday", "Hurry is the oldest trick"}, {"Which file is the trap?", "invoice.pdf.exe", "invoice.pdf", "notes.txt", "Only the last ending counts"},
  {"IT asks for your password", "Never tell", "Tell by phone", "Tell by email", "Real IT never needs it"}, {"A QR code on a parking meter", "Check for a sticker", "Scan and pay", "Share it", "Stuck-on codes lead to fake shops"}};
constexpr int NPHISH = sizeof PHISH / sizeof PHISH[0];
constexpr int NFACTS = sizeof FACTS / sizeof FACTS[0];
static const char* const WORDS[] = {"root", "shell", "admin", "proxy", "patch", "cipher", "token", "kernel", "packet", "socket", "daemon", "vault"};

inline void base64(const char* in, char* out) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; int n = strlen(in);
  for (int i = 0; i < n; i += 3) { uint32_t v = (uint8_t)in[i] << 16 | (i + 1 < n ? (uint8_t)in[i + 1] << 8 : 0) | (i + 2 < n ? (uint8_t)in[i + 2] : 0);
    *out++ = T[v >> 18]; *out++ = T[v >> 12 & 63]; *out++ = i + 1 < n ? T[v >> 6 & 63] : '='; *out++ = i + 2 < n ? T[v & 63] : '='; }
  *out = 0;
}

template <class Rnd> void make(Question& q, Rnd rnd) {
  char a[3][28]; memset(a, 0, sizeof a); q.why = "";
  auto distinct3 = [&](int n, int* k) { k[0] = rnd(n); do k[1] = rnd(n); while (k[1] == k[0]); do k[2] = rnd(n); while (k[2] == k[0] || k[2] == k[1]); };
  int k[3];
  switch (rnd(12)) {
    case 0: distinct3(NPORTS, k); snprintf(q.ask, sizeof q.ask, "What usually runs on port %u?", PORTS[k[0]].n); for (int i = 0; i < 3; i++) snprintf(a[i], 28, "%s", PORTS[k[i]].s); q.why = PORTS[k[0]].why; break;
    case 1: distinct3(NPORTS, k); snprintf(q.ask, sizeof q.ask, "Which port is %s?", PORTS[k[0]].s); for (int i = 0; i < 3; i++) snprintf(a[i], 28, "%u", PORTS[k[i]].n); q.why = PORTS[k[0]].why; break;
    case 2: { int v = 16 + rnd(224), s = 1 + rnd(9); snprintf(q.ask, sizeof q.ask, "0x%02X in decimal?", v); snprintf(a[0], 28, "%d", v); snprintf(a[1], 28, "%d", v + s); snprintf(a[2], 28, "%d", v - 16 + (s == 16)); q.why = "First digit x 16, plus the second"; break; }
    case 3: { int v = 17 + rnd(222); char b[9]; for (int i = 0; i < 8; i++) b[i] = '0' + (v >> (7 - i) & 1); b[8] = 0; snprintf(q.ask, sizeof q.ask, "%.4s %.4s in hex?", b, b + 4); snprintf(a[0], 28, "0x%02X", v); snprintf(a[1], 28, "0x%02X", v ^ 0x10); snprintf(a[2], 28, "0x%02X", v ^ (1 + rnd(15))); q.why = "Four bits make one hex digit"; break; }
    case 4: { int c = 22 + rnd(8); snprintf(q.ask, sizeof q.ask, "Usable hosts in a /%d?", c); long h = (1L << (32 - c)) - 2; snprintf(a[0], 28, "%ld", h); snprintf(a[1], 28, "%ld", h * 2 + 2); snprintf(a[2], 28, "%ld", (h + 2) / 2 - 2 > 0 ? (h + 2) / 2 - 2 : h + 1); q.why = "2 to the free bits, minus 2"; break; }
    case 5: { distinct3(12, k); char r[12]; const char* w = WORDS[k[0]]; int i = 0; for (; w[i]; i++) r[i] = (w[i] - 'a' + 13) % 26 + 'a'; r[i] = 0; snprintf(q.ask, sizeof q.ask, "ROT13: %s", r); for (int j = 0; j < 3; j++) snprintf(a[j], 28, "%s", WORDS[k[j]]); q.why = "Shift 13: doing it twice undoes it"; break; }
    case 6: { distinct3(12, k); char r[16]; base64(WORDS[k[0]], r); snprintf(q.ask, sizeof q.ask, "Base64: %s", r); for (int j = 0; j < 3; j++) snprintf(a[j], 28, "%s", WORDS[k[j]]); q.why = "An encoding, not encryption"; break; }
    case 7: { distinct3(12, k); int sh = 1 + rnd(5); char r[12]; const char* w = WORDS[k[0]]; int i = 0; for (; w[i]; i++) r[i] = (w[i] - 'a' + sh) % 26 + 'a'; r[i] = 0; snprintf(q.ask, sizeof q.ask, "Caesar +%d: %s", sh, r); for (int j = 0; j < 3; j++) snprintf(a[j], 28, "%s", WORDS[k[j]]); q.why = "Step each letter back again"; break; }
    case 8: { int x = 16 + rnd(224), y = 1 + rnd(254); snprintf(q.ask, sizeof q.ask, "0x%02X XOR 0x%02X?", x, y); int v = x ^ y; snprintf(a[0], 28, "0x%02X", v); snprintf(a[1], 28, "0x%02X", v ^ (1 << rnd(4))); snprintf(a[2], 28, "0x%02X", v ^ (16 << rnd(4))); q.why = "Same bits give 0, different give 1"; break; }
    case 9: { int bits = 25 + rnd(4), size = 1 << (32 - bits), net = rnd(256 / size) * size, in = net + 1 + rnd(size - 2), out = (net + size + rnd(256 - size)) % 256, out2; do out2 = (net + size + rnd(256 - size)) % 256; while (out2 == out);
      snprintf(q.ask, sizeof q.ask, "Which is inside 10.0.0.%d/%d?", net, bits); snprintf(a[0], 28, "10.0.0.%d", in); snprintf(a[1], 28, "10.0.0.%d", out); snprintf(a[2], 28, "10.0.0.%d", out2); q.why = "A /25 holds 128 addresses, a /26 holds 64"; break; }
    case 10: { const Fixed& f = PHISH[rnd(NPHISH)]; snprintf(q.ask, sizeof q.ask, "%s", f.q); snprintf(a[0], 28, "%s", f.a); snprintf(a[1], 28, "%s", f.x); snprintf(a[2], 28, "%s", f.y); q.why = f.why; break; }
    default: { const Fixed& f = FACTS[rnd(NFACTS)]; snprintf(q.ask, sizeof q.ask, "%s", f.q); snprintf(a[0], 28, "%s", f.a); snprintf(a[1], 28, "%s", f.x); snprintf(a[2], 28, "%s", f.y); q.why = f.why; }
  }
  q.right = rnd(3); int o = 1;
  for (int i = 0; i < 3; i++) memcpy(q.opt[i], i == q.right ? a[0] : a[o++], 28);
}

// ---- the Firewall game: does this packet get through? ----
struct Packet { const char* from; const char* what; bool ok; const char* why; };
static const Packet PACKETS[] = {
  {"Laptop, going out", "HTTPS 443", true, "Normal browsing"}, {"Laptop, going out", "DNS 53", true, "It needs names"}, {"Internet, coming in", "SMB 445", false, "File sharing never faces the internet"}, {"Internet, coming in", "Telnet 23", false, "Clear text, and full of bots"},
  {"Internet, coming in", "RDP 3389", false, "Remote desktop belongs behind a VPN"}, {"Internet, coming in", "Redis 6379", false, "A database for anyone to read"}, {"VPN user", "SSH 22", true, "Known user, encrypted"}, {"Internet, coming in", "VPN 51820", true, "This is the one door you left open"},
  {"Camera, going out", "Unknown server", false, "Cameras should not phone strangers"}, {"Printer, going out", "SMTP 25", false, "A printer sending mail? Spam bot"}, {"Reply to your request", "HTTPS 443", true, "You asked for it"}, {"Internet, claims 192.168.1.5", "HTTP 80", false, "An inside address from outside is forged"},
  {"Laptop, going out", "NTP 123", true, "Setting the clock"}, {"Guest WiFi", "Your file server", false, "Guests get internet, nothing else"}, {"Guest WiFi", "HTTPS 443, internet", true, "That is what it is for"}, {"Internet, coming in", "Router admin 8443", false, "Admin pages stay inside"},
  {"Laptop, going out", "Port 4444, odd host", false, "A favourite of remote shells"}, {"Update server reply", "HTTPS 443", true, "Patches are good"}, {"Internet, coming in", "Ping, 5,000 a second", false, "That is a flood"}, {"Your phone, inside", "MQTT 8883 to hub", true, "Smart home over TLS"}};
constexpr int NPACKETS = sizeof PACKETS / sizeof PACKETS[0];
}  // namespace dojo
