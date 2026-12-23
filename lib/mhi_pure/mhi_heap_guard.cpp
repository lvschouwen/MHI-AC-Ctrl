#include "mhi_heap_guard.h"

bool mhi_heap_restart_due(MhiHeapGuard* g, uint32_t now_ms, uint32_t free_bytes, uint32_t limit_bytes, uint32_t low_ms,
                          bool allowed) {
  if (now_ms >= MHI_HEAP_MIN_UPTIME_MS) g->old_enough = true;
  if (!allowed || free_bytes >= limit_bytes) {
    g->low = false;
    return false;
  }
  if (!g->low) {
    g->low = true;
    g->since_ms = now_ms;
  }
  return g->old_enough && now_ms - g->since_ms >= low_ms;
}
