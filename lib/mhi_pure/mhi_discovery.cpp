#include "mhi_discovery.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// The templates below add up to about 1.5 KB. On the ESP8266 a plain string
// literal lives in RAM, so there they go to flash and are formatted with
// vsnprintf_P; on the host they are ordinary literals. This is the one place
// in lib/mhi_pure that knows about Arduino.
#if defined(ARDUINO)
#include <pgmspace.h>
#define FMT(s) PSTR(s)
#define MHI_VSNPRINTF vsnprintf_P
#else
#define FMT(s) s
#define MHI_VSNPRINTF vsnprintf
#endif

static const char* const kComponent[MHI_DISCOVERY_ROWS] = {
  "climate", "select", "switch", "binary_sensor", "binary_sensor", "sensor", "sensor", "sensor", "sensor", "sensor",
  "select", "switch", "sensor", "sensor", "sensor",
  "sensor", "sensor", "sensor", "sensor", "binary_sensor", "sensor", "sensor",
  "sensor", "button", "sensor", "binary_sensor", "binary_sensor", "sensor",
  "binary_sensor", "sensor", "sensor",
  "sensor", "sensor", "sensor", "sensor", "sensor", "sensor", "sensor", "sensor",
  "sensor", "sensor", "sensor", "sensor", "sensor", "sensor"};
static const char* const kSuffix[MHI_DISCOVERY_ROWS] = {
  "", "vanes", "silent", "problem", "wiring", "uptime", "free_heap", "rssi", "reset_reason", "wifi_phy",
  "vanes_lr", "3d_auto", "frame_errors", "frame_timeouts", "error_code",
  "outdoor_temp", "current", "energy", "comp_freq", "defrost", "comp_run", "protection",
  "group_role", "restart", "run_time", "cleaning", "external_troom", "crash_info",
  "remote", "iu_fan_speed", "internal_setpoint",
  "expansion_valve", "coil_temp", "version", "discharge_temp", "discharge_superheat", "cmd_unconfirmed",
  "loop_max_ms", "connect_burst_ms",
  "min_free_heap", "max_free_block", "tcp_open", "tcp_closing", "wifi_joins", "wifi_resets"};
static const char* const kHaModes[6] = {"off", "auto", "dry", "cool", "fan_only", "heat"};

struct Out {
  char* buf;
  size_t len;
  size_t n;
  bool overflow;
};

static void put(Out* o, const char* fmt, ...) __attribute__((format(printf, 2, 3)));

static void put(Out* o, const char* fmt, ...) {
  if (o->overflow) return;
  va_list ap;
  va_start(ap, fmt);
  const int r = MHI_VSNPRINTF(o->buf + o->n, o->len - o->n, fmt, ap);
  va_end(ap);
  if (r < 0 || (size_t)r >= o->len - o->n) {
    o->overflow = true;
    return;
  }
  o->n += (size_t)r;
}

static void put_char(Out* o, char c) {
  if (o->overflow) return;
  if (o->n + 1 >= o->len) {
    o->overflow = true;
    return;
  }
  o->buf[o->n++] = c;
  o->buf[o->n] = '\0';
}

// A JSON string: " and \ escaped. Names and templates carry no control characters.
static void put_str(Out* o, const char* s) {
  put_char(o, '"');
  for (; s && *s; s++) {
    if (*s == '"' || *s == '\\') put_char(o, '\\');
    put_char(o, *s);
  }
  put_char(o, '"');
}

static void put_list(Out* o, const char* key, const char* const* items, size_t count) {
  put(o, FMT("\"%s\":["), key);
  for (size_t i = 0; i < count; i++) {
    if (i) put_char(o, ',');
    put_str(o, items[i]);
  }
  put(o, FMT("],"));
}

// The rows of the outdoor device (fork #19): their own dev block, and both the
// uniq_id and the config topic keyed by outdoor_id instead of id_prefix.
// Closed ranges (fork #22): MHI_DISCOVERY_GROUP_ROLE, appended after the
// first block, is a unit row; fork #41 appended a second block.
bool mhi_discovery_is_outdoor_row(MhiDiscoveryRow row) {
  return (row >= MHI_DISCOVERY_OU_OUTDOOR && row <= MHI_DISCOVERY_OU_PROTECTION) ||
         (row >= MHI_DISCOVERY_OU_DISCHARGE_TEMP && row <= MHI_DISCOVERY_OU_SUPERHEAT);
}

MhiDiscoveryRow mhi_discovery_next_outdoor_row(uint8_t from) {
  for (; from < MHI_DISCOVERY_ROWS; from++)
    if (mhi_discovery_is_outdoor_row((MhiDiscoveryRow)from)) return (MhiDiscoveryRow)from;
  return MHI_DISCOVERY_ROWS;
}

// The first outdoor block is the seven rows of fork #19, the second the two of
// fork #41; the unit rows of forks #60, #51 and #71 follow, and the table ends with
// the last of them. MhiDiscoveryRow is append-only: whoever
// appends a row decides in mhi_discovery_is_outdoor_row() whether it is an
// outdoor row, then moves this line.
static_assert(MHI_DISCOVERY_OU_PROTECTION - MHI_DISCOVERY_OU_OUTDOOR == 6, "the outdoor block is OU_OUTDOOR..OU_PROTECTION");
static_assert(MHI_DISCOVERY_WIFI_RESETS + 1 == MHI_DISCOVERY_ROWS,
              "a row appended after MHI_DISCOVERY_WIFI_RESETS: classify it in mhi_discovery_is_outdoor_row() first");

static void head(Out* o, const MhiDiscoveryCtx* c, MhiDiscoveryRow row) {
  // The outdoor rows read the group root (fork #22); it never ends in "/", so
  // no expanded topic holds "//".
  put(o, FMT("{\"~\":\"%s\","), mhi_discovery_is_outdoor_row(row) ? c->group_base : c->base);
  if (row == MHI_DISCOVERY_CLIMATE) {
    // null: the climate is the device's main feature, HA names it after the device.
    put(o, FMT("\"name\":null,\"uniq_id\":\"%s\","), c->climate_id);
    if (c->entity_prefix) put(o, FMT("\"default_entity_id\":\"climate.%s\","), c->entity_prefix);
    return;
  }
  const char* id_prefix = mhi_discovery_is_outdoor_row(row) ? c->outdoor_id : c->id_prefix;
  const char* entity_prefix = mhi_discovery_is_outdoor_row(row) ? c->outdoor_entity_prefix : c->entity_prefix;
  put(o, FMT("\"name\":"));
  put_str(o, c->names[row]);
  put(o, FMT(",\"uniq_id\":\"%s_%s\","), id_prefix, kSuffix[row]);
  if (entity_prefix) {
    // The ID HA derives itself for a device without an area, pinned.
    char slug[48];
    if (mhi_discovery_slug(c->names[row], slug, sizeof(slug)) == 0) {
      o->overflow = true;
      return;
    }
    put(o, FMT("\"default_entity_id\":\"%s.%s_%s\","), kComponent[row], entity_prefix, slug);
  }
}

static void tail(Out* o, const MhiDiscoveryCtx* c, MhiDiscoveryRow row, bool diagnostic) {
  if (diagnostic) put(o, FMT("\"ent_cat\":\"diagnostic\","));
  if (mhi_discovery_is_outdoor_row(row)) {
    // Available while any unit of the group is connected (fork #29): each
    // entry carries its own payloads, since Home Assistant applies the top-level
    // pl_avail only to avty_t. Absolute topics: "~" is the group root.
    if (c->avty_count == 0 || c->avty_count > MHI_DISCOVERY_AVTY_MAX || c->via_device == NULL) {
      o->overflow = true;
      return;
    }
    put(o, FMT("\"avty\":["));
    for (uint8_t i = 0; i < c->avty_count; i++)
      put(o, FMT("%s{\"t\":\"%s%s\",\"pl_avail\":\"%s\",\"pl_not_avail\":\"%s\"}"), i ? "," : "", c->avty_prefix[i],
          c->t_connected, c->connected_on, c->connected_off);
    // The outdoor unit is its own HA device, seen through the lowest unit of
    // the list, the same from every publisher: no sw of its own.
    put(o, FMT("],\"avty_mode\":\"any\",\"dev\":{\"ids\":[\"%s\"],\"name\":"), c->outdoor_id);
    put_str(o, c->outdoor_name);
    put(o, FMT(",\"mf\":\"Mitsubishi Heavy Industries\",\"mdl\":\"outdoor unit\",\"via_device\":\"%s\"}}"), c->via_device);
  }
  else {
    put(o, FMT("\"avty_t\":\"~/%s\",\"pl_avail\":\"%s\",\"pl_not_avail\":\"%s\",\"dev\":{\"ids\":[\""), c->t_connected,
        c->connected_on, c->connected_off);
    put(o, FMT("%s\"],\"name\":"), c->hostname);
    put_str(o, c->device_name);
    put(o, FMT(",\"mf\":\"Mitsubishi Heavy Industries\",\"mdl\":\"MHI-AC-Ctrl\",\"sw\":\"%s\"}}"), c->version);
  }
}

static void state_topic(Out* o, const char* topic) {
  put(o, FMT("\"stat_t\":\"~/%s\","), topic);
}

// An operating-data topic of the outdoor device: GROUP_OP_PREFIX, below the group root's "~".
static void op_state_topic(Out* o, const MhiDiscoveryCtx* c, const char* topic) {
  put(o, FMT("\"stat_t\":\"~/%s%s\","), c->op_prefix, topic);
}

size_t mhi_discovery_slug(const char* name, char* out, size_t out_len) {
  if (!out || out_len == 0) return 0;
  out[0] = '\0';
  if (!name) return 0;
  size_t n = 0;
  bool separator_pending = false;  // written before the next alphanumeric, never at the ends
  for (; *name; name++) {
    const unsigned char ch = (unsigned char)*name;
    const bool alnum = (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
    if (!alnum) {
      if (n > 0) separator_pending = true;
      continue;
    }
    if (n + 1 + (separator_pending ? 1 : 0) >= out_len) {
      out[0] = '\0';
      return 0;
    }
    if (separator_pending) {
      out[n++] = '_';
      separator_pending = false;
    }
    out[n++] = (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : (char)ch;
  }
  out[n] = '\0';
  return n;
}

bool mhi_discovery_modes_valid(const MhiDiscoveryCtx* c) {
  for (size_t i = 0; i < 6; i++)
    if (!c->modes[i] || strcmp(c->modes[i], kHaModes[i]) != 0) return false;
  return true;
}

bool mhi_discovery_row_enabled(MhiDiscoveryRow row, const MhiDiscoveryCtx* c) {
  if (row >= MHI_DISCOVERY_ROWS) return false;  // not a row of the table, like mhi_discovery_topic()
  if (row == MHI_DISCOVERY_OU_KWH) return false;  // retired (fork #22 spec §4.2): KWH is per unit
  if (row == MHI_DISCOVERY_VANES_LR || row == MHI_DISCOVERY_3DAUTO) return c->has_lr;
  if (mhi_discovery_is_outdoor_row(row)) return c->has_outdoor;
  return true;
}

size_t mhi_discovery_topic(MhiDiscoveryRow row, const MhiDiscoveryCtx* c, char* out, size_t out_len) {
  if (!out || out_len == 0 || row >= MHI_DISCOVERY_ROWS) return 0;
  int r;
  if (row == MHI_DISCOVERY_CLIMATE)
    r = snprintf(out, out_len, "%s/%s/%s/config", c->discovery_prefix, kComponent[row], c->climate_id);
  else
    r = snprintf(out, out_len, "%s/%s/%s_%s/config", c->discovery_prefix, kComponent[row],
                 mhi_discovery_is_outdoor_row(row) ? c->outdoor_id : c->id_prefix, kSuffix[row]);
  if (r < 0 || (size_t)r >= out_len) {
    out[0] = '\0';
    return 0;
  }
  return (size_t)r;
}

size_t mhi_discovery_build(MhiDiscoveryRow row, const MhiDiscoveryCtx* c, char* out, size_t out_len) {
  if (!out || out_len == 0 || row >= MHI_DISCOVERY_ROWS) return 0;
  Out o = {out, out_len, 0, false};
  out[0] = '\0';
  head(&o, c, row);
  bool diagnostic = true;
  switch (row) {
    case MHI_DISCOVERY_CLIMATE: {
      diagnostic = false;
      const char* fan_modes[5] = {c->fan[0], c->fan[1], c->fan[2], c->fan[3], c->fan_auto};
      put(&o, FMT("\"mode_cmd_t\":\"~/%s%s\",\"mode_stat_t\":\"~/%s\",\"temp_cmd_t\":\"~/%s%s\",\"temp_stat_t\":\"~/%s\","),
          c->set_prefix, c->t_mode, c->t_mode, c->set_prefix, c->t_tsetpoint, c->t_tsetpoint);
      put(&o, FMT("\"fan_mode_cmd_t\":\"~/%s%s\",\"fan_mode_stat_t\":\"~/%s\",\"swing_mode_cmd_t\":\"~/%s%s\",\"swing_mode_stat_t\":\"~/%s\","),
          c->set_prefix, c->t_fan, c->t_fan, c->set_prefix, c->t_vanes, c->t_vanes);
      put(&o, FMT("\"curr_temp_t\":\"~/%s\",\"act_t\":\"~/%s\","), c->t_troom, c->t_action);
      put_list(&o, "modes", c->modes, 6);
      put_list(&o, "fan_modes", fan_modes, 5);
      put_list(&o, "swing_modes", c->vanes, 6);
      if (c->has_lr) {
        put(&o, FMT("\"swing_h_mode_cmd_t\":\"~/%s%s\",\"swing_h_mode_stat_t\":\"~/%s\","),
            c->set_prefix, c->t_vaneslr, c->t_vaneslr);
        put_list(&o, "swing_h_modes", c->vanes_lr, 8);
      }
      // 10: heat accepts the night-setback range; the firmware refuses below
      // 18 in every other mode (fork #25 F3, mhi_setpoint.h).
      put(&o, FMT("\"min_temp\":10,\"max_temp\":30,\"temp_step\":0.5,"));
      break;
    }
    case MHI_DISCOVERY_VANES:
      diagnostic = false;
      put(&o, FMT("\"stat_t\":\"~/%s\",\"cmd_t\":\"~/%s%s\","), c->t_vanes, c->set_prefix, c->t_vanes);
      put_list(&o, "ops", c->vanes, 6);
      break;
    case MHI_DISCOVERY_SILENT:
      diagnostic = false;
      put(&o, FMT("\"stat_t\":\"~/%s\",\"cmd_t\":\"~/%s%s\",\"pl_on\":\"%s\",\"pl_off\":\"%s\",\"ic\":\"mdi:volume-low\","),
          c->t_silent, c->set_prefix, c->t_silent, c->silent_on, c->silent_off);
      break;
    case MHI_DISCOVERY_PROBLEM:
      state_topic(&o, c->t_errorcode);
      put(&o, FMT("\"val_tpl\":\"{{ 'ON' if value|int(0) != 0 else 'OFF' }}\",\"dev_cla\":\"problem\","));
      break;
    case MHI_DISCOVERY_WIRING:
      state_topic(&o, c->t_wiring);
      put(&o, FMT("\"val_tpl\":\"{{ 'OFF' if value == '%s' else 'ON' }}\",\"dev_cla\":\"problem\","), c->wiring_ok);
      break;
    case MHI_DISCOVERY_UPTIME:
      state_topic(&o, c->t_uptime);
      // No state class: hass-config's reboot counter compares the raw seconds.
      put(&o, FMT("\"dev_cla\":\"duration\",\"unit_of_meas\":\"s\",\"sug_dsp_prc\":0,"));
      break;
    case MHI_DISCOVERY_FREE_HEAP:
      state_topic(&o, c->t_free_heap);
      put(&o, FMT("\"dev_cla\":\"data_size\",\"unit_of_meas\":\"B\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_RSSI:
      state_topic(&o, c->t_rssi);
      put(&o, FMT("\"dev_cla\":\"signal_strength\",\"unit_of_meas\":\"dBm\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_RESET_REASON:
      state_topic(&o, c->t_reset_reason);
      if (c->reset_reason_tpl) {
        put(&o, FMT("\"val_tpl\":"));
        put_str(&o, c->reset_reason_tpl);
        put_char(&o, ',');
      }
      put(&o, FMT("\"ic\":\"mdi:restart-alert\","));
      break;
    case MHI_DISCOVERY_WIFI_PHY:
      state_topic(&o, c->t_wifi_phy);
      put(&o, FMT("\"ic\":\"mdi:wifi-cog\","));
      break;
    case MHI_DISCOVERY_VANES_LR:
      diagnostic = false;
      put(&o, FMT("\"stat_t\":\"~/%s\",\"cmd_t\":\"~/%s%s\","), c->t_vaneslr, c->set_prefix, c->t_vaneslr);
      put_list(&o, "ops", c->vanes_lr, 8);
      break;
    case MHI_DISCOVERY_3DAUTO:
      diagnostic = false;
      put(&o, FMT("\"stat_t\":\"~/%s\",\"cmd_t\":\"~/%s%s\",\"pl_on\":\"%s\",\"pl_off\":\"%s\","),
          c->t_3dauto, c->set_prefix, c->t_3dauto, c->threedauto_on, c->threedauto_off);
      break;
    case MHI_DISCOVERY_FRAME_ERRORS:
      state_topic(&o, c->t_frame_errors);
      put(&o, FMT("\"stat_cla\":\"total_increasing\","));
      break;
    case MHI_DISCOVERY_FRAME_TIMEOUTS:
      state_topic(&o, c->t_frame_timeouts);
      put(&o, FMT("\"stat_cla\":\"total_increasing\","));
      break;
    case MHI_DISCOVERY_ERROR_CODE:
      // The AC's own number; SW-Configuration.md and hass-config carry the meanings.
      state_topic(&o, c->t_errorcode);
      break;
    case MHI_DISCOVERY_OU_OUTDOOR:
      diagnostic = false;
      op_state_topic(&o, c, c->t_op_outdoor);
      put(&o, FMT("\"dev_cla\":\"temperature\",\"unit_of_meas\":\"\xc2\xb0" "C\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_OU_CT:
      diagnostic = false;
      op_state_topic(&o, c, c->t_op_ct);
      put(&o, FMT("\"dev_cla\":\"current\",\"unit_of_meas\":\"A\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_OU_COMP:
      op_state_topic(&o, c, c->t_op_comp);
      put(&o, FMT("\"dev_cla\":\"frequency\",\"unit_of_meas\":\"Hz\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_OU_DEFROST:
      op_state_topic(&o, c, c->t_op_defrost);
      put(&o, FMT("\"pl_on\":\"%s\",\"pl_off\":\"%s\","), c->defrost_on, c->defrost_off);
      break;
    case MHI_DISCOVERY_OU_COMP_RUN:
      op_state_topic(&o, c, c->t_op_total_comp_run);
      put(&o, FMT("\"dev_cla\":\"duration\",\"unit_of_meas\":\"h\",\"stat_cla\":\"total_increasing\","));
      break;
    case MHI_DISCOVERY_OU_PROTECTION:
      op_state_topic(&o, c, c->t_op_protection_no);  // the number, not a text
      break;
    case MHI_DISCOVERY_GROUP_ROLE:
      // 0 member, 1 publisher, 2 outdoor ID mismatch, 3 version mismatch; the
      // wording is Home Assistant's (fork #22 spec §3).
      state_topic(&o, c->t_group);
      break;
    case MHI_DISCOVERY_RESTART:
      // set/reset reset, as the command does today (fork #24). Home Assistant's
      // button: cmd_t, pl_prs, dev_cla restart, ent_cat config; no state.
      diagnostic = false;
      put(&o, FMT("\"cmd_t\":\"~/%s%s\",\"pl_prs\":\"%s\",\"dev_cla\":\"restart\",\"ent_cat\":\"config\","),
          c->set_prefix, c->t_request_reset, c->request_reset);
      break;
    case MHI_DISCOVERY_RUN_TIME:
      // The AC's own counter of this indoor unit, in hours (100 h steps), under
      // the unit's own operating-data prefix (fork #27). Home Assistant turns
      // it into the filter-cleaning reminder.
      put(&o, FMT("\"stat_t\":\"~/%s%s\",\"dev_cla\":\"duration\",\"unit_of_meas\":\"h\",\"stat_cla\":\"total_increasing\","),
          c->unit_op_prefix, c->t_op_total_iu_run);
      break;
    case MHI_DISCOVERY_CLEANING:
      // Allergen Clear: the unit reads off while its fan runs for 1.5 h (fork #25).
      put(&o, FMT("\"stat_t\":\"~/%s\",\"pl_on\":\"%s\",\"pl_off\":\"%s\",\"dev_cla\":\"running\","),
          c->t_cleaning, c->cleaning_on, c->cleaning_off);
      break;
    case MHI_DISCOVERY_TROOM_EXTERNAL:
      // On while a fresh set/Troom value is the AC's room temperature, Off once
      // it fell back to its own sensor (fork #25 C3).
      put(&o, FMT("\"stat_t\":\"~/%s\",\"pl_on\":\"%s\",\"pl_off\":\"%s\",\"ic\":\"mdi:thermometer-check\","),
          c->t_troom_external, c->troom_external_on, c->troom_external_off);
      break;
    case MHI_DISCOVERY_CRASH_INFO:
      // The CPU's exception cause of the last crash, -1 without one; reason,
      // epc1 and excvaddr as attributes (fork #25, mhi_crash_info.h).
      put(&o, FMT("\"stat_t\":\"~/%s\",\"val_tpl\":\"{{ value_json.exccause }}\",\"json_attr_t\":\"~/%s\",\"ic\":\"mdi:bug-outline\","),
          c->t_crash_info, c->t_crash_info);
      break;
    case MHI_DISCOVERY_REMOTE:
      // On while no SPI echo flag is set: the IR remote made the last change
      // (fork #39, mhi_remote.h). Home Assistant's re-asserts yield to it.
      diagnostic = false;
      put(&o, FMT("\"stat_t\":\"~/%s\",\"pl_on\":\"%s\",\"pl_off\":\"%s\",\"ic\":\"mdi:remote\","),
          c->t_remote, c->remote_on, c->remote_off);
      break;
    case MHI_DISCOVERY_IU_FAN_SPEED:
      // The indoor fan's actual step: 8 while the remote's HI POWER runs, which
      // Fan (3) does not show (fork #39). A number; HA derives HI POWER.
      put(&o, FMT("\"stat_t\":\"~/%s%s\",\"stat_cla\":\"measurement\",\"ic\":\"mdi:fan\","),
          c->unit_op_prefix, c->t_op_iu_fanspeed);
      break;
    case MHI_DISCOVERY_INTERNAL_SETPOINT:
      // The setpoint the unit regulates on: Tsetpoint +2 in heat, +0.5 in the
      // remote's ECO (fork #39). HA derives ECO from it.
      put(&o, FMT("\"stat_t\":\"~/%s%s\",\"dev_cla\":\"temperature\",\"unit_of_meas\":\"\xc2\xb0" "C\",\"stat_cla\":\"measurement\","),
          c->unit_op_prefix, c->t_op_tsetpoint);
      break;
    case MHI_DISCOVERY_EXPANSION_VALVE:
      // This indoor circuit's expansion valve opening, in pulses (fork #41):
      // hass-config splits the outdoor unit's power by each unit's share.
      put(&o, FMT("\"stat_t\":\"~/%s%s\",\"unit_of_meas\":\"pulses\",\"stat_cla\":\"measurement\",\"ic\":\"mdi:valve\","),
          c->unit_op_prefix, c->t_op_ou_eev1);
      break;
    case MHI_DISCOVERY_COIL_TEMP:
      // The indoor heat exchanger (THI-R1), whole degrees from a rough formula:
      // a trend and an icing signal, not a precise value (fork #41).
      put(&o, FMT("\"stat_t\":\"~/%s%s\",\"dev_cla\":\"temperature\",\"unit_of_meas\":\"\xc2\xb0" "C\",\"stat_cla\":\"measurement\","),
          c->unit_op_prefix, c->t_op_thi_r1);
      break;
    case MHI_DISCOVERY_VERSION:
      // The git hash the firmware was built from; the same text as dev.sw (fork #41).
      state_topic(&o, c->t_version);
      put(&o, FMT("\"ic\":\"mdi:tag-outline\","));
      break;
    case MHI_DISCOVERY_OU_DISCHARGE_TEMP:
      // The compressor's discharge pipe; 30 stands for 30 °C or less (fork #41).
      op_state_topic(&o, c, c->t_op_td);
      put(&o, FMT("\"dev_cla\":\"temperature\",\"unit_of_meas\":\"\xc2\xb0" "C\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_OU_SUPERHEAT:
      // Discharge superheat, a temperature difference: kelvin without the
      // temperature class, which HA would convert as an absolute (fork #41).
      op_state_topic(&o, c, c->t_op_tdsh);
      put(&o, FMT("\"unit_of_meas\":\"K\",\"stat_cla\":\"measurement\",\"ic\":\"mdi:thermometer-lines\","));
      break;
    case MHI_DISCOVERY_CMD_UNCONFIRMED:
      // Writes the AC never showed (fork #60): a counter, so a lost command is visible.
      state_topic(&o, c->t_cmd_unconfirmed);
      put(&o, FMT("\"stat_cla\":\"total_increasing\",\"ic\":\"mdi:alert-circle-outline\","));
      break;
    case MHI_DISCOVERY_LOOP_MAX:
      // The longest time the AC link went unserved since the last report (fork #51).
      state_topic(&o, c->t_loop_max);
      put(&o, FMT("\"dev_cla\":\"duration\",\"unit_of_meas\":\"ms\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_CONNECT_BURST:
      // How long the last MQTT connect and subscribe blocked the main loop (fork #51).
      state_topic(&o, c->t_connect_burst);
      put(&o, FMT("\"dev_cla\":\"duration\",\"unit_of_meas\":\"ms\",\"stat_cla\":\"measurement\","));
      break;
    // Fork #71: what a Wi-Fi outage does to the heap.
    case MHI_DISCOVERY_MIN_FREE_HEAP:
      state_topic(&o, c->t_min_free_heap);
      put(&o, FMT("\"dev_cla\":\"data_size\",\"unit_of_meas\":\"B\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_MAX_FREE_BLOCK:
      state_topic(&o, c->t_max_free_block);
      put(&o, FMT("\"dev_cla\":\"data_size\",\"unit_of_meas\":\"B\",\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_TCP_OPEN:
      state_topic(&o, c->t_tcp_open);
      put(&o, FMT("\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_TCP_CLOSING:
      state_topic(&o, c->t_tcp_closing);
      put(&o, FMT("\"stat_cla\":\"measurement\","));
      break;
    case MHI_DISCOVERY_WIFI_JOINS:
      state_topic(&o, c->t_wifi_joins);
      put(&o, FMT("\"stat_cla\":\"total_increasing\","));
      break;
    case MHI_DISCOVERY_WIFI_RESETS:
      state_topic(&o, c->t_wifi_resets);
      put(&o, FMT("\"stat_cla\":\"total_increasing\","));
      break;
    case MHI_DISCOVERY_OU_KWH:  // retired (fork #22): never built, so never published, and never empty
    case MHI_DISCOVERY_ROWS:    // excluded above; keeps -Wswitch exhaustive
      out[0] = '\0';
      return 0;
  }
  tail(&o, c, row, diagnostic);
  if (o.overflow) {
    out[0] = '\0';
    return 0;
  }
  return o.n;
}
