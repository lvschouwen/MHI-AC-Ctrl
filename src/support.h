#pragma once

#include "MHI-AC-Ctrl-core.h"
#include "MHI-AC-Ctrl.h"

// VERSION is the short git commit hash of this build, with "-dirty" appended
// when tracked files were modified. scripts/build_version.py generates the
// header into the build directory before every build (fork issue #13).
#include "build_version.h"

// *** Configuration ***
//
// Every setting below is a default. There are two ways to override one without
// editing this file, which matters because this file is tracked in git and
// credentials must not be:
//
//   1. Create src/config_defaults.h with your own #defines. It is included
//      first and it is in .gitignore, so it never lands in a commit. This is
//      the recommended way.
//   2. Pass -D FOO=bar in build_flags for a PlatformIO environment. This is
//      how the ci-* environments exercise the #ifdef matrix.
//
// The boolean feature switches further down stay commented out on purpose:
// they are tested with #ifdef, so defining them at all turns them on.

#include "mhi_config.h"

#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif
#ifndef HOSTNAME
#define HOSTNAME "MHI-AC-Ctrl"
#endif

//#define RESCUE_AP_PASSWORD "..."                  // fork #28: when defined, a unit without a Wi-Fi link for RESCUE_AP_AFTER_MIN opens
                                                    // its own WPA2 access point RESCUE_AP_SSID with this password (8..63 characters),
                                                    // serving OTA only at 192.168.4.1, for RESCUE_AP_MIN; then it tries the normal join again
#ifndef RESCUE_AP_SSID
#define RESCUE_AP_SSID HOSTNAME "-rescue"
#endif
#ifndef RESCUE_AP_AFTER_MIN
#define RESCUE_AP_AFTER_MIN 15                      // long enough for a router reboot and the 11g fallback (#17, 5 min)
#endif
#ifndef RESCUE_AP_BACKOFF_MAX_MIN
#define RESCUE_AP_BACKOFF_MAX_MIN 120               // fork #58: each window with no link doubles the wait before the next, up to this; the first is always after RESCUE_AP_AFTER_MIN
#endif
#ifndef RESCUE_AP_MIN
#define RESCUE_AP_MIN 10                            // a station connected to the access point keeps it up
#endif
#ifdef RESCUE_AP_PASSWORD
static_assert(sizeof(RESCUE_AP_PASSWORD) - 1 >= 8 && sizeof(RESCUE_AP_PASSWORD) - 1 <= 63,
              "RESCUE_AP_PASSWORD must be 8..63 characters (WPA2): the access point is never open");
static_assert(sizeof(RESCUE_AP_SSID) - 1 >= 1 && sizeof(RESCUE_AP_SSID) - 1 <= 32, "RESCUE_AP_SSID must be 1..32 characters");
static_assert(RESCUE_AP_AFTER_MIN >= 1 && RESCUE_AP_MIN >= 1, "the rescue access point's times are whole minutes, at least 1");
static_assert(RESCUE_AP_BACKOFF_MAX_MIN >= RESCUE_AP_AFTER_MIN, "RESCUE_AP_BACKOFF_MAX_MIN must be at least RESCUE_AP_AFTER_MIN (equal means no back off)");
static_assert(RESCUE_AP_BACKOFF_MAX_MIN <= 70000, "RESCUE_AP_BACKOFF_MAX_MIN in ms must fit 32 bits (at most 70000 minutes)");
#endif

#ifndef WiFI_SEARCHStrongestAP
#define WiFI_SEARCHStrongestAP true                 // when false then the first WiFi access point with matching SSID found is used.
                                                    // when true then the strongest WiFi access point with matching SSID found is used, it doesn't work with hidden SSID
#endif

#ifndef WiFI_SEARCH_FOR_STRONGER_AP_INTERVALL
#define WiFI_SEARCH_FOR_STRONGER_AP_INTERVALL 12    // WiFi network re-scan interval in minutes with alternate to +5dB stronger signal if detected
#endif

#ifndef DIAG_DEFAULT
#define DIAG_DEFAULT true                           // whether diag/frame (the status-frame change topic) is on after boot; set/Diag switches it at runtime
#endif

// Home Assistant MQTT discovery (fork #4 batch B, SW-Configuration.md "Home
// Assistant discovery"). Off by default: HA's climate accepts only its own mode
// names, so a build for it also sets the PAYLOAD_MODE_* texts (see the docs).
//#define HA_DISCOVERY true                           // uncomment to publish the discovery configs after every MQTT connect
#ifndef HA_DISCOVERY_PREFIX
#define HA_DISCOVERY_PREFIX "homeassistant"         // HA's discovery prefix
#endif
#ifndef HA_DEVICE_NAME
#define HA_DEVICE_NAME HOSTNAME                     // the device the entities belong to; HA prefixes every entity name with it
#endif
#ifndef HA_CLIMATE_ID
#define HA_CLIMATE_ID HOSTNAME                      // unique_id of the climate entity
#endif
#ifndef HA_ID_PREFIX
#define HA_ID_PREFIX HOSTNAME                       // unique_id prefix of the other entities: <prefix>_vanes, _silent, _problem, _wiring, _uptime, _free_heap, _rssi, _reset_reason, _wifi_phy, _vanes_lr, _3d_auto, _frame_errors, _frame_timeouts, _error_code, _group_role, _restart, _run_time, _cleaning, _external_troom, _crash_info, _remote, _iu_fan_speed, _internal_setpoint, _expansion_valve, _coil_temp, _version, _cmd_unconfirmed, _loop_max_ms, _connect_burst_ms
#endif
//#define HA_ENTITY_PREFIX "ac_slaapkamer"          // when defined, every entity gets default_entity_id: climate.<prefix>, and <domain>.<prefix>_<slug of its name> for the rest (what HA derives itself); lower case a-z 0-9 _
#ifndef HA_NAME_VANES
#define HA_NAME_VANES "Vanes"                       // entity names, shown after the device name
#endif
#ifndef HA_NAME_SILENT
#define HA_NAME_SILENT "Silent"
#endif
#ifndef HA_NAME_PROBLEM
#define HA_NAME_PROBLEM "Problem"
#endif
#ifndef HA_NAME_WIRING
#define HA_NAME_WIRING "Wiring"
#endif
#ifndef HA_NAME_UPTIME
#define HA_NAME_UPTIME "Uptime"
#endif
#ifndef HA_NAME_FREE_HEAP
#define HA_NAME_FREE_HEAP "Free heap"
#endif
#ifndef HA_NAME_RSSI
#define HA_NAME_RSSI "Wi-Fi signal"
#endif
#ifndef HA_NAME_RESET_REASON
#define HA_NAME_RESET_REASON "Reset reason"
#endif
#ifndef HA_NAME_WIFI_PHY
#define HA_NAME_WIFI_PHY "Wi-Fi PHY"
#endif
#ifndef HA_NAME_VANES_LR
#define HA_NAME_VANES_LR "Vanes left/right"
#endif
#ifndef HA_NAME_3DAUTO
#define HA_NAME_3DAUTO "3D auto"
#endif
#ifndef HA_NAME_FRAME_ERRORS
#define HA_NAME_FRAME_ERRORS "Frame errors"
#endif
#ifndef HA_NAME_FRAME_TIMEOUTS
#define HA_NAME_FRAME_TIMEOUTS "Frame timeouts"
#endif
#ifndef HA_NAME_ERROR_CODE
#define HA_NAME_ERROR_CODE "Error code"
#endif
// The outdoor device (fork #19). Every unit is a candidate publisher since
// fork #22: the group's publisher sends it (GROUP_ROOT below).
//#define HA_OUTDOOR_ID "ac_outdoor"                // default: derived at boot from GROUP_ROOT, <slug of GROUP_ROOT>_outdoor, so every member of the group derives the same
#ifndef HA_OUTDOOR_NAME
#define HA_OUTDOOR_NAME "AC outdoor unit"
#endif
//#define HA_OUTDOOR_ENTITY_PREFIX "ac_outdoor"       // same idea as HA_ENTITY_PREFIX, for the outdoor entities
// The outdoor entities are named without "outdoor": the device already is
// "AC outdoor unit", and Home Assistant shows "<device> <entity>".
#ifndef HA_NAME_OU_OUTDOOR
#define HA_NAME_OU_OUTDOOR "Temperature"
#endif
#ifndef HA_NAME_OU_CT
#define HA_NAME_OU_CT "Current"
#endif
#ifndef HA_NAME_OU_KWH
#define HA_NAME_OU_KWH "Energy"
#endif
#ifndef HA_NAME_OU_COMP
#define HA_NAME_OU_COMP "Compressor frequency"
#endif
#ifndef HA_NAME_OU_DEFROST
#define HA_NAME_OU_DEFROST "Defrost"
#endif
#ifndef HA_NAME_OU_COMP_RUN
#define HA_NAME_OU_COMP_RUN "Compressor run time"
#endif
#ifndef HA_NAME_OU_PROTECTION
#define HA_NAME_OU_PROTECTION "Protection state"
#endif
#ifndef HA_NAME_GROUP_ROLE
#define HA_NAME_GROUP_ROLE "Group role"             // the diagnostic sensor on the Group topic (fork #22)
#endif
#ifndef HA_NAME_RESTART
#define HA_NAME_RESTART "Restart"                   // the button that sends set/reset reset (fork #24)
#endif
#ifndef HA_NAME_RUN_TIME
#define HA_NAME_RUN_TIME "Run time"                 // the indoor unit's own run hours, OpData/TOTAL-IU-RUN (fork #27)
#endif
#ifndef HA_NAME_CLEANING
#define HA_NAME_CLEANING "Cleaning"                 // Allergen Clear running (fork #25)
#endif
#ifndef HA_NAME_REMOTE
#define HA_NAME_REMOTE "Remote"                     // the last change came from the IR remote (fork #39)
#endif
#ifndef HA_NAME_IU_FAN_SPEED
#define HA_NAME_IU_FAN_SPEED "Indoor fan speed"     // OpData/IU-FANSPEED; 8 = HI POWER (fork #39)
#endif
#ifndef HA_NAME_INTERNAL_SETPOINT
#define HA_NAME_INTERNAL_SETPOINT "Internal setpoint"  // OpData/Tsetpoint; +0.5 = ECO (fork #39)
#endif
#ifndef HA_NAME_EXPANSION_VALVE
#define HA_NAME_EXPANSION_VALVE "Expansion valve"   // OpData/OU-EEV1, this indoor circuit's valve in pulses (fork #41)
#endif
#ifndef HA_NAME_COIL_TEMP
#define HA_NAME_COIL_TEMP "Coil temperature"        // OpData/THI-R1, the indoor heat exchanger, rough (fork #41)
#endif
#ifndef HA_NAME_VERSION
#define HA_NAME_VERSION "Version"                   // the Version topic, the build's git hash (fork #41)
#endif
#ifndef HA_NAME_CMD_UNCONFIRMED
#define HA_NAME_CMD_UNCONFIRMED "Unconfirmed commands"  // the CmdUnconfirmed topic (fork #60)
#endif
#ifndef HA_NAME_LOOP_MAX
#define HA_NAME_LOOP_MAX "Longest AC link gap"       // the LoopMaxMs topic (fork #51)
#endif
#ifndef HA_NAME_CONNECT_BURST
#define HA_NAME_CONNECT_BURST "MQTT connect burst"   // the ConnectBurstMs topic (fork #51)
#endif
#ifndef HA_NAME_MIN_FREE_HEAP
#define HA_NAME_MIN_FREE_HEAP "Lowest free heap"  // the MinFreeHeap topic (fork #71)
#endif
#ifndef HA_NAME_MAX_FREE_BLOCK
#define HA_NAME_MAX_FREE_BLOCK "Largest free block"  // the MaxFreeBlock topic (fork #71)
#endif
#ifndef HA_NAME_TCP_OPEN
#define HA_NAME_TCP_OPEN "TCP connections open"  // the TcpOpen topic (fork #71)
#endif
#ifndef HA_NAME_TCP_CLOSING
#define HA_NAME_TCP_CLOSING "TCP connections closing"  // the TcpClosing topic (fork #71)
#endif
#ifndef HA_NAME_WIFI_JOINS
#define HA_NAME_WIFI_JOINS "Wi-Fi joins"  // the WifiJoins topic (fork #71)
#endif
#ifndef HA_NAME_WIFI_RESETS
#define HA_NAME_WIFI_RESETS "Wi-Fi resets"  // the WifiResets topic (fork #71)
#endif
#ifndef HA_NAME_OU_DISCHARGE_TEMP
#define HA_NAME_OU_DISCHARGE_TEMP "Discharge temperature"  // OpData/TD, the outdoor device (fork #41)
#endif
#ifndef HA_NAME_OU_SUPERHEAT
#define HA_NAME_OU_SUPERHEAT "Discharge superheat"  // OpData/TDSH, the outdoor device (fork #41)
#endif
#ifndef HA_NAME_CRASH_INFO
#define HA_NAME_CRASH_INFO "Crash info"             // the last crash's exccause, CrashInfo (fork #25)
#endif
#ifndef HA_NAME_TROOM_EXTERNAL
#define HA_NAME_TROOM_EXTERNAL "External Troom"     // a fresh set/Troom value is the AC's room temperature (fork #25)
#endif
//#define HA_RESET_REASON_TPL "{{ value }}"         // when defined, the reset-reason sensor's value_template (a Jinja template, e.g. a translation table)

#ifndef TELEMETRY_PERIOD
#define TELEMETRY_PERIOD 300                        // seconds between publishes of RSSI, Uptime, FreeHeap and the group record while MQTT is connected, 1..86400
#endif
#if TELEMETRY_PERIOD < 1 || TELEMETRY_PERIOD > 86400
#error "TELEMETRY_PERIOD must be 1..86400 seconds: the group record is re-sent every period and a unit counts as gone after 3 of them, in 32-bit milliseconds (fork #22)"
#endif

#ifndef HEAP_RESTART_BELOW
#define HEAP_RESTART_BELOW 8192                     // restart when the free heap stays below this many bytes for 5 min while the AC is off (fork #71); 0 turns it off
#endif

#ifndef HEAP_RESTART_URGENT_BELOW
#define HEAP_RESTART_URGENT_BELOW 4096              // restart, also while the AC is on, when the largest free block stays below this many bytes for 1 min (fork #71); 0 turns it off
#endif

#ifndef MQTT_SERVER
#define MQTT_SERVER "192.168.178.111"               // broker name or IP address of the broker
#endif
#ifndef MQTT_PORT
#define MQTT_PORT 1883                              // port number used by the broker
#endif
#ifndef MQTT_USER
#define MQTT_USER ""                                // if authentication is not used, leave it empty
#endif
#ifndef MQTT_PASSWORD
#define MQTT_PASSWORD ""                            // if authentication is not used, leave it empty
#endif
#ifndef MQTT_PREFIX
#define MQTT_PREFIX HOSTNAME "/"                    // basic prefix used for publishing AC data (e.g. for status),
                                                    // replace "/" by e.g. "/Living-Room/" when you have multiple ACs
#endif
#ifndef MQTT_SET_PREFIX
#define MQTT_SET_PREFIX MQTT_PREFIX "set/"          // prefix for subscribing set commands, must end with a "/"
#endif
#ifndef MQTT_OP_PREFIX
#define MQTT_OP_PREFIX MQTT_PREFIX "OpData/"        // prefix for publishing operating data, must end with a "/"
#endif
#ifndef MQTT_ERR_OP_PREFIX
#define MQTT_ERR_OP_PREFIX MQTT_PREFIX "ErrOpData/" // prefix for publishing operating data from last error, must end with a "/"
#endif

// The outdoor election (fork #22, SW-Configuration.md "Several indoor units
// on one outdoor unit"): the indoor units of one outdoor unit share GROUP_ROOT
// and elect the one that writes the outdoor unit's values under
// GROUP_OP_PREFIX. A single split needs nothing: its root is its own
// MQTT_PREFIX, so its topics stay where they are.
#ifndef GROUP_ROOT
#define GROUP_ROOT MQTT_PREFIX                      // topic root shared by the units of one outdoor unit, ends in "/", at most 64 characters
#ifndef GROUP_OP_PREFIX
#define GROUP_OP_PREFIX MQTT_OP_PREFIX              // without a GROUP_ROOT a custom MQTT_OP_PREFIX keeps its topics
#endif
#endif
#ifndef GROUP_OP_PREFIX
#define GROUP_OP_PREFIX GROUP_ROOT "OpData/"        // where the publisher writes the outdoor unit's values
#endif

#ifndef OTA_HOSTNAME
#define OTA_HOSTNAME HOSTNAME                       // default for the OTA_HOSTNAME is the HOSTNAME
#endif
#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""                             // Enter an OTA password (required, see below)
#endif
// An empty OTA_PASSWORD leaves OTA open to anyone on the LAN (setupOTA() then
// skips setPassword), so a build without one is refused. Only the ci-* envs,
// whose images are never flashed, define ALLOW_EMPTY_OTA_PASSWORD to opt out.
#ifndef ALLOW_EMPTY_OTA_PASSWORD
static_assert(sizeof(OTA_PASSWORD) > 1, "OTA_PASSWORD is empty: set it in src/config_defaults.h (see SW-Configuration.md, OTA Settings)");
#endif

#ifndef TEMP_MEASURE_PERIOD
#define TEMP_MEASURE_PERIOD 0                       // period in seconds for temperature measurement with the external DS18x20 temperature sensor
                                                    // enter 0 if you don't use the DS18x20
#endif
#ifndef ONE_WIRE_BUS
#define ONE_WIRE_BUS 4                              // D2, PIN for connecting temperature sensor DS18x20 DQ pin
#endif
#ifndef ROOM_TEMP_DS18X20_OFFSET
#define ROOM_TEMP_DS18X20_OFFSET 0.0                // Temperature offset for DS18x20 sensor, can be positive or negative (examples: 0.0, -1.0, 1.5)
#endif

//#define ROOM_TEMP_DS18X20                           // use room temperature from DS18x20

#ifndef HEAT_SHIFT_OFFSET
#define HEAT_SHIFT_OFFSET 2.0                       // °C the unit adds to its heat setpoint (OpData/Tsetpoint 20 at 18): added to the
                                                    // shifted room temperature for a heat target below 18 (fork #30)
#endif

#ifndef ROOM_TEMP_MQTT_SET_TIMEOUT
#define ROOM_TEMP_MQTT_SET_TIMEOUT  300             // time in seconds, after this time w/o receiving a valid room temperature
                                                    // via MQTT fallback to IU temperature sensor value; above Home
                                                    // Assistant's 60 s heartbeat (fork #25 C3; upstream 40)
#endif

//#define POWERON_WHEN_CHANGING_MODE true           // uncomment it to switch on the AC when the mode (heat, cool, dry etc.) is changed
                                                    // used e.g. for home assistant support

#ifndef TROOM_FILTER_LIMIT
#define TROOM_FILTER_LIMIT 0.25                     // Defines from which Troom delta value a new Troom value is pubslised. Resolution 0.25°C.
                                                    // With a smaller resolution, Troom could toggle more. So deactivate the filter use 0.
#endif
//#define ENHANCED_RESOLUTION true                    // when using Tsetpoint with x.5 degrees, airco will use (x+1).0 setpoint
                                                    // uncomment this to compensatie (offset) Troom for this.
                                                    // this will simulate .x degrees resolution
//#define RESET_CRASH_COMMAND                        // test builds only: set/reset crash, one deliberate exception for the
                                                    // safe-mode and crash-details proofs (fork #23, #25); never in production
//#define CONTINUE_WITHOUT_MQTT true                  // uncomment if communication with AC has to continue when MQTT or WiFi connection is disconnected.
                                                    // When Troom is supplied from external, it will fallback to AC internal Troom temperature sensor
                                                    // When ROOM_TEMP_DS18X20 is used, it will use room temperature from DS18x20
//#define USE_EXTENDED_FRAME_SIZE true                // uncomment if you want to use de extended frame size (33) which is used by the WF-RAC module
                                                    // Then it will be possible to get and set the 3D auto and vanes left/right



// *** The configuration ends here ***

#include <ESP8266WiFi.h>        // https://github.com/esp8266/Arduino/tree/master/libraries/ESP8266WiFi
#include "mqtt_socket.h"
#include <PubSubClient.h>       // https://github.com/hmueller01/pubsubclient3
#include <ArduinoOTA.h>         // https://github.com/esp8266/Arduino/tree/master/libraries/ArduinoOTA

#if TEMP_MEASURE_PERIOD > 0
#include <OneWire.h>            // https://www.pjrc.com/teensy/td_libs_OneWire.html
#include <DallasTemperature.h>  // https://github.com/milesburton/Arduino-Temperature-Control-Library
#endif

#ifdef ROOM_TEMP_DS18X20
#if (TEMP_MEASURE_PERIOD == 0)
#error "You have to use a value>0 for TEMP_MEASURE_PERIOD when you want to use DS18x20 as an external temperature sensor"
#endif
#endif

#ifdef HA_OUTDOOR_DEVICE
#error "HA_OUTDOOR_DEVICE was removed (fork #22): every unit is a candidate publisher now; give the units of one outdoor unit the same GROUP_ROOT"
#endif

// The group's configuration (fork #22 spec §2), checked with the rules the
// units apply to each other's records.
#include "mhi_crash_info.h"
#include "mhi_group.h"
#include "mhi_subscribe_window.h"
static_assert(mhi_group_root_valid(GROUP_ROOT),
              "GROUP_ROOT must be 1..64 characters, end in / and contain no + # ; \" \\, space or control character");
// PubSubClient3 refuses a SUBSCRIBE that does not fit its buffer (5 bytes of
// header, message ID, topic length, topic, QoS), and since fork #22 a failed
// subscribe drops the connection: the unit would reconnect every 5 s.
static_assert(5 + 2 + 2 + sizeof(MQTT_SET_PREFIX "#") - 1 + 1 <= MQTT_MAX_PACKET_SIZE,
              "MQTT_SET_PREFIX is too long to subscribe to <MQTT_SET_PREFIX>#");
static_assert(5 + 2 + 2 + sizeof(GROUP_ROOT "members/+") - 1 + 1 <= MQTT_MAX_PACKET_SIZE,
              "GROUP_ROOT is too long to subscribe to <GROUP_ROOT>members/+");
// PubSubClient3 drops a received packet larger than its buffer whole, and the
// firmware never enlarges it: a longer root would make every unit drop the
// others' records, and two publishers would never see each other.
static_assert(mhi_group_record_packet_max(sizeof(GROUP_ROOT) - 1) <= MQTT_MAX_PACKET_SIZE,
              "the largest group record packet does not fit PubSubClient's receive buffer: shorten GROUP_ROOT");
// CrashInfo is published retained at every connect (fork #25, #61): header, topic
// length, topic and the longest payload must fit PubSubClient3's buffer.
static_assert(5 + 2 + sizeof(MQTT_PREFIX TOPIC_CRASH_INFO) - 1 + MHI_CRASH_INFO_JSON_MAX <= MQTT_MAX_PACKET_SIZE,
              "MQTT_PREFIX is too long to publish CrashInfo");
static_assert(!mhi_group_starts_with(GROUP_ROOT "members/", MQTT_SET_PREFIX),
              "<GROUP_ROOT>members/ must not start with MQTT_SET_PREFIX: the records would be read as commands");
static_assert(mhi_group_host_valid(HOSTNAME), "HOSTNAME must be 1..32 characters without / + # ; \" \\");
// Every record carries MQTT_PREFIX and the outdoor ID, and a peer rejects a
// record whose fields break the record's rules (spec §5.1): check them here.
static_assert(mhi_group_prefix_valid(MQTT_PREFIX),
              "MQTT_PREFIX must be 1..64 characters, end in / and contain no ; + # \" \\, space or control character");
#ifdef HA_OUTDOOR_ID
static_assert(mhi_group_id_valid(HA_OUTDOOR_ID),
              "HA_OUTDOOR_ID must be 1..40 characters without ; / + # \" \\, space or control character");
#else
static_assert(mhi_group_default_outdoor_id_len(GROUP_ROOT) <= MHI_GROUP_ID_MAX,
              "the outdoor ID derived from GROUP_ROOT is longer than 40 characters: define HA_OUTDOOR_ID");
#endif

extern MqttSocket espClient;                                    // the MQTT socket; main.cpp sets its timeout (fork #49)
extern PubSubClient MQTTclient;
// The window after a subscribe in which set/* messages may be retained redeliveries
// (fork #50, mhi_subscribe_window.h): at least 3 s, extended to 1 s after each message
// that arrives in it, never beyond 30 s. A human press in HA comes later than that.
constexpr uint32_t kSubscribeMinMs = 3000;
constexpr uint32_t kSubscribeQuietMs = 1000;
constexpr uint32_t kSubscribeCapMs = 30000;
extern MhiSubscribeWindow subscribe_window;                              // marks each completed subscribe; retained set/* messages arrive right after (fork #50)

// Result of the boot-time wiring check: 0 when all three pins looked right,
// otherwise a bitmask of MhiWiringFault. A fault does not stop the program -
// it is published to the diagnostics topic and the unit stays reachable over
// OTA, which is the only way to fix a board that is already inside an AC.
extern uint8_t wiring_faults;

void MeasureFrequency();                                      // measures the frequency of the SPI pins
void initWiFi();                                              // basic WiFi initialization
void setupWiFi(int& WiFiStatus);                              // setup WIFi connection to AP
bool rescue_loop();                                           // fork #28: every loop() pass; true while the rescue access point is up (OTA only)
int MQTTreconnect();                                          // (re)connect to MQTT broker
void mqtt_drop_connection();                                  // close the TCP connection (not MQTTclient.disconnect(), which suppresses the will) so the next pass reconnects and resubscribes everything (fork #22)
void publishTelemetry();                                      // call every loop() pass: advances the uptime counter; publishes RSSI, Uptime, FreeHeap every TELEMETRY_PERIOD s while connected
void publish_cmd_ok();                                        // last MQTT cmd was o.k.
void publish_cmd_unknown();                                   // last MQTT cmd was unknown
void publish_cmd_invalidparameter();                          // a paramter of the last MQTT was wrong
void output_P(ACStatus status, PGM_P topic, PGM_P payload);   // publish via MQTT
uint32_t heap_sample();                                       // every loop() pass: tracks the lowest free heap, returns the largest free block (measured once a second)
void note_core_loop_begin();  // before each mhi_ac_ctrl_core.loop(): the longest start-to-start gap is LoopMaxMs (fork #51)
void note_cmd_unconfirmed(uint32_t count);  // the core's CmdUnconfirmed counter, published with the telemetry (fork #60)
void note_frame_result(int ret);  // count mhi_ac_ctrl_core.loop()'s return towards FrameErrors/FrameTimeouts (fork #21)
const char* outdoor_id();                                     // HA_OUTDOOR_ID, or the one derived from GROUP_ROOT (fork #22)
uint32_t uptime_seconds();                                    // the Uptime counter, advanced to now; the group record carries it (fork #22)

void setupOTA();                                              // initialize and start OTA
void setup_ds18x20();                                         // setup the temperature measurement
byte getDs18x20Temperature(int temp_hysterese);               // read the temperature from the DS18x20 sensor

#define WIFI_CONNECT_SCANNING 4
#define WIFI_CONNECT_SCANNING_DONE 3
#define WIFI_CONNECT_TIMEOUT 2
#define WIFI_CONNECT_ONGOING 1
#define WIFI_CONNECT_OK 0

#define MQTT_NOT_CONNECTED 2
#define MQTT_RECONNECTED 1
#define MQTT_CONNECT_OK 0

#define DS18X20_NOT_CONNECTED 1