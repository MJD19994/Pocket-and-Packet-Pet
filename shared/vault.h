// ============================================================================
//  vault.h - locks the WiFi password before it is saved on the board
//  AES-256-GCM. The key is worked out from numbers burned into this one chip,
//  so it is never in the flash: a copy of the flash, or its contents moved to
//  another board, does not give the password away.
//  It does NOT stop someone who has the pet itself and knows what they are
//  doing. They can read the same numbers from the chip, and this code is public.
//  Both pets use this one file. The label below is part of the key, so changing it loses saved passwords.
//  No Arduino code: packet-pet/firmware/test/test_vault.cpp checks it on a PC.
// ============================================================================
#pragma once
#include <psa/crypto.h>
#include <stdint.h>
#include <string.h>

namespace vault {
constexpr size_t MOST = 63, CHIP = 22, NONCE = 12, ROOM = 64, TAG = 16;     // longest WiFi password; 6 bytes of address + 16 of unique number
struct Box { uint8_t version, nonce[NONCE], body[ROOM + TAG]; };            // always the same size, so it does not show the length either

inline void wipe(void* p, size_t n) { volatile uint8_t* b = (volatile uint8_t*)p; while (n--) *b++ = 0; }

inline bool key(const uint8_t* chip, psa_key_id_t& id) {
  static const char LABEL[] = "Packet Pet WiFi password 1"; uint8_t in[sizeof LABEL + CHIP], k[32]; size_t n = 0;
  memcpy(in, LABEL, sizeof LABEL); memcpy(in + sizeof LABEL, chip, CHIP);
  bool ok = psa_crypto_init() == PSA_SUCCESS && psa_hash_compute(PSA_ALG_SHA_256, in, sizeof in, k, sizeof k, &n) == PSA_SUCCESS;
  psa_key_attributes_t a = PSA_KEY_ATTRIBUTES_INIT; psa_set_key_usage_flags(&a, PSA_KEY_USAGE_ENCRYPT | PSA_KEY_USAGE_DECRYPT); psa_set_key_algorithm(&a, PSA_ALG_GCM); psa_set_key_type(&a, PSA_KEY_TYPE_AES); psa_set_key_bits(&a, 256);
  ok = ok && psa_import_key(&a, k, sizeof k, &id) == PSA_SUCCESS; wipe(in, sizeof in); wipe(k, sizeof k); return ok;
}
// The network's name is locked in with the password, so one cannot be paired with another.
inline size_t about(const char* ssid, uint8_t* out) { size_t n = strlen(ssid); if (n > 32) n = 32; out[0] = 1; memcpy(out + 1, ssid, n); return n + 1; }

// nonce: NONCE fresh random bytes each time
inline bool lock(const char* pass, const char* ssid, const uint8_t* chip, const uint8_t* nonce, Box& b) {
  size_t len = strlen(pass), n = 0; if (len > MOST) return false;
  uint8_t plain[ROOM] = {0}, ad[33]; memcpy(plain, pass, len); b.version = 1; memcpy(b.nonce, nonce, NONCE);
  psa_key_id_t id; bool ok = key(chip, id);
  if (ok) { ok = psa_aead_encrypt(id, PSA_ALG_GCM, b.nonce, NONCE, ad, about(ssid, ad), plain, ROOM, b.body, sizeof b.body, &n) == PSA_SUCCESS && n == sizeof b.body; psa_destroy_key(id); }
  wipe(plain, sizeof plain); return ok;
}
// pass needs ROOM bytes. False, and an empty pass, when it was locked on another chip, for another network, or is damaged.
inline bool unlock(const Box& b, const char* ssid, const uint8_t* chip, char* pass) {
  pass[0] = 0; if (b.version != 1) return false;
  uint8_t plain[ROOM], ad[33]; size_t n = 0; psa_key_id_t id; bool ok = key(chip, id);
  if (ok) { ok = psa_aead_decrypt(id, PSA_ALG_GCM, b.nonce, NONCE, ad, about(ssid, ad), b.body, sizeof b.body, plain, ROOM, &n) == PSA_SUCCESS && n == ROOM && !plain[ROOM - 1]; psa_destroy_key(id); }
  if (ok) memcpy(pass, plain, ROOM);
  wipe(plain, sizeof plain); return ok;
}
}  // namespace vault
