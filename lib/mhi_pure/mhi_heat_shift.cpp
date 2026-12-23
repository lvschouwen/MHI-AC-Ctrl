#include "mhi_heat_shift.h"

#include <math.h>

void mhi_heat_shift_init(MhiHeatShift* s) {
  s->target = NAN;
  s->confirmed = false;
  s->bus_db2 = MHI_HEAT_SHIFT_DB2_UNKNOWN;
}

bool mhi_heat_shift_active(const MhiHeatShift* s) {
  return !isnan(s->target);
}

static bool end(MhiHeatShift* s) {
  const bool was = mhi_heat_shift_active(s);
  s->target = NAN;
  s->confirmed = false;
  return was;
}

bool mhi_heat_shift_request(MhiHeatShift* s, float celsius, bool heat, uint8_t* db2) {
  if (!heat || !(celsius < MHI_HEAT_SHIFT_BELOW)) return end(s);
  // A move within a confirmed shift keeps DB2 at 18, so it stays confirmed;
  // otherwise the echo confirms it, or DB2 is already 18 and none will come.
  if (!(mhi_heat_shift_active(s) && s->confirmed)) s->confirmed = s->bus_db2 == MHI_HEAT_SHIFT_DB2;
  s->target = celsius;
  *db2 = MHI_HEAT_SHIFT_DB2;
  return false;
}

bool mhi_heat_shift_on_bus_db2(MhiHeatShift* s, uint8_t db2) {
  db2 &= 0x7f;
  s->bus_db2 = db2;
  if (!mhi_heat_shift_active(s)) return false;
  if (db2 == MHI_HEAT_SHIFT_DB2) {
    s->confirmed = true;
    return false;
  }
  return s->confirmed && end(s);
}

bool mhi_heat_shift_on_mode(MhiHeatShift* s, bool heat) {
  return !heat && end(s);
}

float mhi_heat_shift_troom(const MhiHeatShift* s, float room_celsius, float offset) {
  if (!mhi_heat_shift_active(s)) return room_celsius;
  return room_celsius + (MHI_HEAT_SHIFT_BELOW - s->target) + offset;
}

float mhi_heat_shift_setpoint(const MhiHeatShift* s, uint8_t db2) {
  db2 &= 0x7f;
  if (mhi_heat_shift_active(s) && db2 == MHI_HEAT_SHIFT_DB2) return s->target;
  return db2 / 2.0f;
}

#define PACK_MAGIC 0x48530000u  // "HS", then the target in half degrees and its complement

uint32_t mhi_heat_shift_pack(const MhiHeatShift* s) {
  if (!mhi_heat_shift_active(s)) return 0;
  const uint8_t half = (uint8_t)(s->target * 2.0f + 0.5f);
  return PACK_MAGIC | ((uint32_t)half << 8) | (uint8_t)~half;
}

bool mhi_heat_shift_unpack(MhiHeatShift* s, uint32_t word) {
  const uint8_t half = (uint8_t)(word >> 8);
  if ((word & 0xffff0000u) != PACK_MAGIC || (uint8_t)word != (uint8_t)~half) return false;
  if (half < 20 || half >= MHI_HEAT_SHIFT_DB2) return false;  // 10 up to 18, what set/Tsetpoint accepts
  s->target = half / 2.0f;
  s->confirmed = true;
  return true;
}
