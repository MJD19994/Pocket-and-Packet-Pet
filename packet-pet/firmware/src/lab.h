// ============================================================================
//  lab.h - what the home checkup looks for, and what to do about it
//  The checkup only asks "does this port answer?". It never logs in, guesses a
//  password or sends an exploit. No Arduino code in here.
// ============================================================================
#pragma once
#include <stdint.h>

namespace lab {
struct Service { uint16_t port; const char* name; uint8_t risk; const char* advice; };   // risk 0 fine, 1 look at it, 2 fix it
static const Service SERVICES[] = {
  {21, "FTP", 2, "Clear-text login: use SFTP"}, {22, "SSH", 0, "Use keys, not passwords"}, {23, "Telnet", 2, "Switch it off"}, {80, "Web page", 1, "Change its default login"},
  {139, "NetBIOS", 1, "Old Windows sharing: turn off"},
  {445, "SMB shares", 1, "Check who can read them"}, {554, "Camera RTSP", 1, "Set a camera password"}, {1883, "MQTT", 2, "Add a login, or TLS on 8883"}, {3306, "MySQL", 1, "Allow only the hosts that need it"}, {3389, "RDP", 1, "Needs a strong login"},
  {5432, "PostgreSQL", 1, "Allow only the hosts that need it"}, {5555, "Android ADB", 2, "Turn off network debugging"}, {5900, "VNC", 2, "Weak login: use a VPN"}, {6379, "Redis", 2, "No login by default: add one"}, {8080, "Web admin", 1, "Change its default login"}};
constexpr int NSERV = sizeof SERVICES / sizeof SERVICES[0];

static_assert(NSERV <= 16, "one bit each in a uint16_t");
struct Host { uint32_t ip; uint16_t open, fine = 0; };     // ip in normal order, open = one bit per service, fine = the ones you marked on the Fix-it page
constexpr int MAX_HOSTS = 48;

inline bool isPrivate(uint32_t ip) { return (ip >> 24) == 10 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8; }
// The addresses to check: your own subnet, never more than the 254 around you, never a public one.
// A device that joins a network shouts for an address (DHCP), and everybody hears it. True: this is such a call, and mac is who called.
inline bool joining(const uint8_t* d, int len, uint8_t* mac) {
  static const uint8_t COOKIE[4] = {99, 130, 83, 99};
  if (len < 244 || d[0] != 1 || d[1] != 1 || d[2] != 6 || memcmp(d + 236, COOKIE, 4)) return false;
  for (int i = 240; i < len && d[i] != 255;) { if (!d[i]) { i++; continue; } if (i + 1 >= len || i + 2 + d[i + 1] > len) return false; if (d[i] == 53 && d[i + 1] == 1) { if (d[i + 2] != 1 && d[i + 2] != 3) return false; memcpy(mac, d + 28, 6); return true; } i += 2 + d[i + 1]; }
  return false;
}
inline bool range(uint32_t me, uint32_t mask, uint32_t& first, uint32_t& last) {
  if (!isPrivate(me)) return false;
  uint32_t inv = ~mask; if (inv & (inv + 1)) return false;                                // not a real netmask
  if (inv > 0xFF) mask = 0xFFFFFF00u;
  uint32_t net = me & mask, top = net | ~mask;
  if (top - net < 2) return false;
  first = net + 1; last = top - 1; return isPrivate(first) && isPrivate(last);
}
inline char grade(int red, int yellow) { return red >= 4 ? 'F' : red >= 2 ? 'D' : red ? 'C' : yellow > 4 ? 'B' : 'A'; }
struct Report {
  Host h[MAX_HOSTS]; int hosts = 0; bool full = false;
  int count(int risk) const { int n = 0; for (int i = 0; i < hosts; i++) for (int s = 0; s < NSERV; s++) n += (h[i].open & ~h[i].fine) >> s & 1 && SERVICES[s].risk == risk; return n; }
  char grade() const { return lab::grade(count(2), count(1)); }
  // n-th finding, riskiest first, and the ones you marked as fine last
  bool finding(int n, uint32_t& ip, int& serv, bool* fine = nullptr) const {
    for (int f = 0; f < 2; f++) for (int r = 2; r >= 0; r--) for (int i = 0; i < hosts; i++) for (int s = 0; s < NSERV; s++) if ((h[i].open >> s & 1) && (h[i].fine >> s & 1) == f && SERVICES[s].risk == r && n-- == 0) { ip = h[i].ip; serv = s; if (fine) *fine = f; return true; }
    return false;
  }
  int findings() const { int n = 0; for (int i = 0; i < hosts; i++) for (int s = 0; s < NSERV; s++) n += h[i].open >> s & 1; return n; }
};
}  // namespace lab
