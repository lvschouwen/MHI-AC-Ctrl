// When to restart because the heap is nearly gone (fork #71).
//
// Wi-Fi outages can cost heap that never comes back, probably inside the Wi-Fi
// SDK, and a unit without heap ends in a crash at a moment nobody chose. A
// restart gives it all back, so it is done early, while nobody needs the unit:
// the heap must stay below the limit for a while (a closing connection holds
// 1-2 KB for minutes and gives them back), and every pass must be idle.
// Pure logic, no Arduino. Wrap-safe at the millis() rollover.

#pragma once

#include <stdint.h>

#define MHI_HEAP_LOW_MS 300000u         // the heap must be low, and the unit idle, this long
#define MHI_HEAP_MIN_UPTIME_MS 3600000u // no restart sooner after boot, so a build that is always low cannot loop

struct MhiHeapGuard {
  uint32_t since_ms;  // when the current low, idle stretch started
  bool low;           // in such a stretch
  bool old_enough;    // up for MHI_HEAP_MIN_UPTIME_MS (latched, so the millis() wrap is harmless)
};

// Every loop() pass; now_ms counts from boot. limit_bytes 0 turns it off. True: restart now.
bool mhi_heap_restart_due(MhiHeapGuard* g, uint32_t now_ms, uint32_t free_bytes, uint32_t limit_bytes, bool idle);
