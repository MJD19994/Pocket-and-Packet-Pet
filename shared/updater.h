// ============================================================================
//  updater.h - fetches a new version over WiFi, for boards with room for two
//  copies of the firmware (the LilyGO T-Display-S3). Include it in one .cpp only.
//  What it sends: web requests to this project's own website, for a short note
//  that says what is new, and for the firmware itself after you press install.
//  How it stays safe:
//  - The website has to prove who it is (HTTPS, checked against the usual certificates).
//  - The new version goes into the spare half of the flash. The running one stays.
//  - It only counts when its length and SHA-256 match the note.
//  - Until it has run for KEEP_AFTER_MS, any restart brings the old version back.
//  - A new version that hangs is restarted after TRIAL_MS, which brings the old one back too.
// ============================================================================
#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <Preferences.h>
#include <atomic>
#include <memory>
#include <esp_ota_ops.h>
#include <esp_timer.h>
#include <psa/crypto.h>
#include "update.h"
#include "version.h"

#ifndef UPDATE_SITE
#define UPDATE_SITE "https://mjd19994.github.io/Pocket-and-Packet-Pet/firmware/"
#endif

constexpr uint32_t TRIAL_MS = 120000;
inline esp_timer_handle_t trialTimer = nullptr;
inline bool onTrial() { esp_ota_img_states_t st; return esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY; }

// Arduino would accept a new version the moment it starts. This hands that decision to keep() below.
// It is called before setup(), so the timer also catches a version that hangs in there.
extern "C" bool verifyRollbackLater() {
  if (onTrial()) {
    esp_timer_create_args_t a = {}; a.callback = [](void*) { esp_restart(); }; a.name = "trial";
    if (esp_timer_create(&a, &trialTimer) == ESP_OK) esp_timer_start_once(trialTimer, TRIAL_MS * 1000ull);
  }
  return true;
}

class Updater {
 public:
  static constexpr uint32_t KEEP_AFTER_MS = 20000;
  update::Status s;

  // id: the pet's folder on the website, as in flasher/builds.json
  void begin(const char* id) {
    folder = id; const esp_partition_t* spare = esp_ota_get_next_update_partition(nullptr); s.can = spare && spare != esp_ota_get_running_partition();
    store.begin("update", false); if (store.isKey("bad")) strlcpy(bad, store.getString("bad", "").c_str(), sizeof bad);
    if (store.isKey("to")) told(store.getString("to", ""));
    if (!onTrial()) keep();
  }
  // Call it all the time. The new version has proved itself once it has run for a while.
  void loop(uint32_t now) { if (!kept && now > KEEP_AFTER_MS && now - keptAt > 5000) { keptAt = now; keep(); } }
  // Tries again later when the board could not note it down.
  void keep() {
    if (onTrial()) {
      if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) { Serial.println("update: could not keep the new version yet"); return; }
      Serial.println("update: keeping the new version");
    }
    if (trialTimer) { esp_timer_stop(trialTimer); esp_timer_delete(trialTimer); trialTimer = nullptr; }
    if (store.isKey("to")) store.remove("to");
    kept = true;
  }

  // WiFi has to be on already. Both work in the background: poll() says when they have finished, and s has the outcome.
  void look() { start(false); }
  void install() { start(true); }
  void cancel() { stopIt = true; }
  bool running() const { return task; }
  void finish() { cancel(); while (task) delay(10); poll(); }   // the longest wait is one network timeout
  bool poll() { s.percent = done; if (task || !waiting) return false; waiting = false; if (result == update::READY) s.offer = found; s.state = result; return true; }
  bool worthTelling() const { return s.ready() && strcmp(s.offer.version, bad); }   // not again about one that did not start

 private:
  const char* folder = ""; Preferences store; char bad[update::VERSION_ROOM] = ""; bool waiting = false, wanted = false; uint32_t keptAt = 0;
  std::atomic<bool> task{false}, stopIt{false}, kept{false}; std::atomic<uint8_t> done{0}; update::State result = update::IDLE; update::Offer found;   // the task writes found, and poll() hands it over

  void told(const String& to) {
    if (to == PET_VERSION) s.state = update::UPDATED;
    else { s.state = update::WENT_BACK; store.putString("bad", to); store.remove("to"); strlcpy(bad, to.c_str(), sizeof bad); }
    Serial.printf("update: %s\n", s.state == update::UPDATED ? "this is the new version" : "the new version did not start, so this is the old one again");
  }
  void start(bool get) {
    if (task) return;
    wanted = get; stopIt = false; done = 0; waiting = true; task = true; s.state = get ? update::LOADING : update::ASKING;
    if (xTaskCreate([](void* me) { ((Updater*)me)->work(); vTaskDelete(nullptr); }, "update", 12288, this, 1, nullptr) != pdPASS) { result = update::CUT_OFF; task = false; }
  }
  void work() { update::State r = wanted ? fetch() : ask(); result = stopIt && r != update::STARTING ? update::IDLE : r; Serial.printf("update: finished with %d, %u bytes of memory free\n", (int)result, (unsigned)ESP.getFreeHeap()); task = false; }

  // 0 when nothing answered.
  static int get(HTTPClient& http, NetworkClientSecure& tls, const String& url) {
    tls.useBuiltinCACertBundle(); http.setTimeout(8000); http.setConnectTimeout(8000); http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (!http.begin(tls, url)) return 0;
    int code = http.GET(); Serial.printf("update: %s says %d\n", url.c_str(), code); return code;
  }
  update::State ask() {
    NetworkClientSecure tls; HTTPClient http; update::Offer o;
    if (get(http, tls, String(UPDATE_SITE) + folder + "/latest.txt") != 200 || http.getSize() > 1000) return update::NO_ANSWER;
    String text = http.getString(); http.end(); if (!update::parse(text.c_str(), o)) return update::NO_ANSWER;
    if (!update::newer(o.version, PET_VERSION)) return update::NEWEST;
    found = o; return update::READY;
  }
  update::State fetch() {
    for (int i = 0; i < 1200 && !kept && !stopIt; i++) delay(50);      // a version still on trial may not install another
    if (!kept) return update::CUT_OFF;
    const update::Offer o = s.offer; const esp_partition_t* spare = esp_ota_get_next_update_partition(nullptr); if (!spare || !o.size || o.size > spare->size) return update::DAMAGED;
    NetworkClientSecure tls; HTTPClient http;
    if (get(http, tls, String(UPDATE_SITE) + folder + "/firmware.bin?v=" + o.version) != 200) return update::CUT_OFF;       // the version is there so that no cache hands over the one before
    if (http.getSize() != (int)o.size) return update::DAMAGED;
    esp_ota_handle_t h; if (esp_ota_begin(spare, OTA_WITH_SEQUENTIAL_WRITES, &h) != ESP_OK) return update::CUT_OFF;
    std::unique_ptr<uint8_t[]> buf(new uint8_t[4096]); psa_hash_operation_t sum = PSA_HASH_OPERATION_INIT; uint8_t got[32]; size_t n = 0; uint32_t at = 0, heard = millis();
    bool ok = psa_crypto_init() == PSA_SUCCESS && psa_hash_setup(&sum, PSA_ALG_SHA_256) == PSA_SUCCESS; NetworkClient* in = http.getStreamPtr();
    while (ok && at < o.size && !stopIt) {
      int k = in->available(); if (k > 0) k = in->read(buf.get(), min<uint32_t>(4096, o.size - at));
      if (k <= 0) { if (millis() - heard > 15000 || !in->connected()) break; delay(5); continue; }
      heard = millis(); ok = psa_hash_update(&sum, buf.get(), k) == PSA_SUCCESS && esp_ota_write(h, buf.get(), k) == ESP_OK; at += k; done = (uint64_t)at * 100 / o.size; delay(1);
    }
    bool whole = ok && at == o.size, same = whole && psa_hash_finish(&sum, got, sizeof got, &n) == PSA_SUCCESS && n == 32 && !memcmp(got, o.sha, 32); psa_hash_abort(&sum); http.end();
    if (!same || stopIt) { esp_ota_abort(h); return whole ? update::DAMAGED : update::CUT_OFF; }
    if (esp_ota_end(h) != ESP_OK) return update::DAMAGED;      // reads it back from the flash and checks it once more
    if (store.putString("to", o.version) == 0 || esp_ota_set_boot_partition(spare) != ESP_OK) { store.remove("to"); return update::DAMAGED; }
    return update::STARTING;
  }
};
