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
struct Host { uint32_t ip; uint16_t open; };               // ip in normal order, open = one bit per service
constexpr int MAX_HOSTS = 48;

inline bool isPrivate(uint32_t ip) { return (ip >> 24) == 10 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8; }
// The addresses to check: your own subnet, never more than the 254 around you, never a public one.
inline bool range(uint32_t me, uint32_t mask, uint32_t& first, uint32_t& last) {
  if (!isPrivate(me)) return false;
  uint32_t inv = ~mask; if (inv & (inv + 1)) return false;                                // not a real netmask
  if (inv > 0xFF) mask = 0xFFFFFF00u;
  uint32_t net = me & mask, top = net | ~mask;
  if (top - net < 2) return false;
  first = net + 1; last = top - 1; return isPrivate(first) && isPrivate(last);
}
struct Report {
  Host h[MAX_HOSTS]; int hosts = 0; bool full = false;
  int count(int risk) const { int n = 0; for (int i = 0; i < hosts; i++) for (int s = 0; s < NSERV; s++) n += (h[i].open >> s & 1) && SERVICES[s].risk == risk; return n; }
  char grade() const { int r = count(2), y = count(1); return r >= 4 ? 'F' : r >= 2 ? 'D' : r ? 'C' : y > 4 ? 'B' : 'A'; }
  // n-th finding, riskiest first
  bool finding(int n, uint32_t& ip, int& serv) const {
    for (int r = 2; r >= 0; r--) for (int i = 0; i < hosts; i++) for (int s = 0; s < NSERV; s++) if ((h[i].open >> s & 1) && SERVICES[s].risk == r && n-- == 0) { ip = h[i].ip; serv = s; return true; }
    return false;
  }
  int findings() const { return count(0) + count(1) + count(2); }
};
}  // namespace lab
