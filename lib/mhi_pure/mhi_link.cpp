#include "mhi_link.h"

bool mhi_link_dropped(bool* was_up, bool is_up) {
  const bool dropped = *was_up && !is_up;
  *was_up = is_up;
  return dropped;
}

bool mhi_wifi_link_lost(bool believed_up, bool connected_now) {
  return believed_up && !connected_now;
}

bool mhi_scan_gave_up(int scan_state, uint32_t waited_ms, uint32_t limit_ms) {
  if (scan_state == MHI_SCAN_FAILED) return true;
  if (scan_state == MHI_SCAN_RUNNING) return waited_ms > limit_ms;
  return false;
}

void mhi_retry_reset(MhiRetryPacer* pacer) {
  pacer->last_ms = 0;
  pacer->attempted = false;
}

bool mhi_retry_due(MhiRetryPacer* pacer, uint32_t now_ms, uint32_t interval_ms) {
  // Unsigned subtraction, so the millis() wrap after 49.7 days is harmless.
  if (pacer->attempted && now_ms - pacer->last_ms < interval_ms)
    return false;
  pacer->last_ms = now_ms;
  pacer->attempted = true;
  return true;
}

void mhi_session_started(MhiSessionHold* h, uint32_t now_ms) {
  h->since_ms = now_ms;
  h->stable = 0;
  h->holding = false;
}

void mhi_session_alive(MhiSessionHold* h, uint32_t now_ms, uint32_t stable_ms) {
  if (h->stable || now_ms - h->since_ms < stable_ms) return;
  h->stable = 1;
  h->shorts = 0;
}

void mhi_session_ended(MhiSessionHold* h, uint32_t now_ms) {
  if (h->stable) return;
  if (h->shorts < UINT8_MAX) h->shorts++;
  h->since_ms = now_ms;
  h->holding = true;
}

bool mhi_session_holding(MhiSessionHold* h, uint32_t now_ms, uint32_t hold_ms, uint32_t max_ms) {
  if (!h->holding) return false;
  uint32_t wait = hold_ms;
  for (uint8_t i = 1; i < h->shorts && wait < max_ms; i++) wait *= 2;
  if (wait > max_ms) wait = max_ms;
  if (now_ms - h->since_ms < wait) return true;
  h->holding = false;
  return false;
}

void mhi_settle_start(MhiSettle* s, uint32_t now_ms) {
  s->since_ms = now_ms;
  s->settled = false;
}

bool mhi_settled(MhiSettle* s, uint32_t now_ms, uint32_t wait_ms) {
  if (!s->settled && now_ms - s->since_ms >= wait_ms) s->settled = true;
  return s->settled;
}
