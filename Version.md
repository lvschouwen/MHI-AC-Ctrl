MHI-AC-Ctrl by absalom-muc

**Adaptions since version 2.8** (not released)
- [Move from unmaintained knolleary/pubsubclient to hmueller01/pubsubclient3](https://github.com/absalom-muc/MHI-AC-Ctrl/pull/212)
- [Introduce a passive mode to allow RC timer](https://github.com/absalom-muc/MHI-AC-Ctrl/pull/220)
- converted to a PlatformIO project with pinned dependencies; `MHI-AC-Ctrl.ino` is now `src/main.cpp` and the Arduino IDE is no longer supported
- configuration can be supplied in the gitignored `src/config_defaults.h` instead of editing `support.h`, so credentials stay out of commits
- frame checksums and the room temperature conversions moved to `lib/mhi_pure`, covered by host tests that run without hardware
- `scripts/check.sh` (the gate, run before every push; there is no GitHub Actions) builds the whole `#ifdef` matrix, runs the host tests plain and under ASan/UBSan, runs cppcheck and asserts the firmware still fits its flash budget
- a failed boot-time wiring check no longer halts in `while (1)`. It is published to the new `Wiring` topic and the unit keeps running, so it stays reachable over OTA
- the SPI read loop now times out waiting for a rising clock edge, as it already did for a falling one
- MQTT payloads are copied into a bounded buffer instead of being NUL-terminated inside the client's receive buffer
- `output_P()` no longer builds the topic with an off-by-one `strncat_P`, and refuses to publish rather than using an uninitialised topic for an unknown status type
- `mhi_ac_ctrl_core.loop()` returns an error code rather than a call counter that goes negative after ~3.4 years
- a DS18x20 can now report temperatures below 0 °C, and DallasTemperature 4.x fault codes are recognised explicitly instead of being caught by the sanity clamp
- with `POWERON_WHEN_CHANGING_MODE`, `Mode` no longer shows the last operating mode of an AC that is off. After every MQTT reconnect or reboot, v2.8 published it just before `Off`, which Home Assistant recorded as a brief switch-on
- topic and payload text can be set in `src/config_defaults.h` like every other option, so a build using Home Assistant's lower-case mode names no longer means editing `MHI-AC-Ctrl.h`, where a fresh checkout silently reverts the change
- a boot-time MISO fault leaves MISO an input instead of driving against whatever else drives the line; the unit stays on WiFi/MQTT/OTA and keeps reading status, the AC just gets no frames (error state after ~120 s), instead of v2.8's reboot loop
- bug sweep (#10): Wi-Fi scan gets a timeout instead of hanging forever; `WIFI_LOST`/`MQTT_LOST` counters actually count; `set/Tsetpoint` acks on `cmd_received`; `Troom` resends after an MQTT reconnect; `set/PassiveMode` rejects unknown payloads; `set/Mode` matches the published "off" text; DS18x20 re-applies after a Troom timeout and re-inits a replugged sensor in `Tds1820`-only builds
- new status topic `Action` (#16): what the AC is doing (`off`/`idle`/`cooling`/`heating`/`drying`/`fan`), decoded from DB13, in Home Assistant's `hvac_action` names
- MQTT reconnects paced to one per 5 s (#15), so a refusing broker or restart no longer resets Wi-Fi within milliseconds
- dependencies refreshed 2026-09-15: PubSubClient3 3.3.1 (3.3.2 since, for a `handlePacket()` offset truncation fix)
- WiFi PHY mode fallback (#17): tries 802.11g after 5 min without a link (some routers refuse the default 802.11n, [#224](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/224)), alternates back after another 5 min; new `WIFI_PHY` status topic
- periodic telemetry (#18): `RSSI`, new `Uptime` and `FreeHeap` published at MQTT connect and every `TELEMETRY_PERIOD` s; new `ResetReason` topic exposes silent watchdog reboots
- protocol discovery tooling (#4, batch A): `diag/frame` (changed status bytes), `diag/opdata` (undecoded operating data with value), `set/OpDataRequest` (ask for any code) — turns "what does this button do" into a five-minute test
- named vanes, Silent and HA discovery (#4, batch B): `Vanes` publishes named positions and accepts them on `set/Vanes`; new `Silent` topic/`set/Silent` (opdata `0xDD`); with `HA_DISCOVERY`, climate + vane select + Silent switch + problem/wiring sensors are published after every MQTT connect
- discovery entity IDs (#4): `HA_ENTITY_PREFIX` pins `default_entity_id` so IDs survive an area assignment or lost registry
- left/right louvers, 3D auto, outdoor device, counters (#20, #19, #21): `VanesLR` named positions; `HA_OUTDOOR_DEVICE` gives the shared outdoor unit its own HA device via `via_device`; new `FrameErrors`/`FrameTimeouts`; named `Fan` levels; HA sensors for `Errorcode`/`OpData/PROTECTION-NO`, tabulated in `SW-Configuration.md`
- outdoor election, crash-loop safe mode, ride-alongs (#22, #23, #24): indoor units sharing an outdoor unit elect one (via `<GROUP_ROOT>members/` records) to publish the outdoor values and its HA configs; `Group` topic + sensor show each unit's role; `HA_OUTDOOR_DEVICE` removed, `KWH` stays per unit, `TELEMETRY_PERIOD` must be 1..86400. Three crashes within 120 s of boot trigger 10-minute safe mode (Wi-Fi/OTA only); `SafeMode` topic counts entries; `set/reset crash` tests it; new HA Restart button; `Discovery` reports `skipped` for configs that didn't fit
- fixes (#49, #50, #56, #57, #58): MQTT socket and WiFiClient timeouts of 2 s (a slow broker no longer starves the AC link for up to 15 s); `set/reset` is ignored right after a subscribe while a retained burst may still be arriving (a retained `set/reset` can no longer reboot the unit in a loop); a missing DS18x20 is looked for again every minute; **without `CONTINUE_WITHOUT_MQTT` a Wi-Fi outage or the rescue access point now also stops AC serving, like an MQTT outage** (builds with `CONTINUE_WITHOUT_MQTT` are unchanged); the rescue access point backs off during a long outage (new `RESCUE_AP_BACKOFF_MAX_MIN`, default 120; the first window is unchanged)
- `set/` commands (#55, #67): the parser moved out of `main.cpp` into `lib/mhi_pure/mhi_cmd` with host tests (behaviour unchanged); a retained `set/*` message is now ignored, found by its MQTT retain flag, so a stale retained `set/Mode`, `set/Power` or `set/Tsetpoint` can no longer override your last choice at reconnect, while live commands right after a reconnect still work. `set/reset` is also ignored in the first seconds after a connect (3 s, extended while `set/` messages keep arriving, at most 30 s)
- queued commands survive a failed frame (#48): `set/` power, mode, setpoint, fan, vanes, left/right vanes, 3D auto, `ErrOpData` and Silent stay pending until a frame that carried them has passed its signature and checksum checks, instead of being cleared when the frame was built; a newer command overwrites an older pending one, and a command that never gets a good frame is dropped after 5 frame builds
- new status topic `CmdUnconfirmed` (#60) with a diagnostic discovery row `Unconfirmed commands`: counts `set/` power, mode, setpoint, fan and vanes writes whose value the AC never showed within 100 valid frames after the frame that carried them, and commands dropped after 5 failed frame builds (#48); an IR remote press in that time resolves the check without a count; counter only, no retry
- new status topics `LoopMaxMs` and `ConnectBurstMs` (#51) with diagnostic discovery rows `Longest AC link gap` and `MQTT connect burst`: how long the AC link went unserved (longest gap between two `loop()` calls since the last report, with the telemetry) and how long the last MQTT connect and subscribe blocked the main loop (once per connect), to confirm or rule out the connect burst as the cause of #31
- `CrashInfo` (#61) also says what the AC was doing when the unit crashed: `power`, `mode`, `tset` and `troom` appended as numbers (255: not seen yet); the existing keys are unchanged, and a record from older firmware simply has no such fields
- bad links (#71): an MQTT packet that could only be sent in part now drops the connection at once, so the next packet no longer lands inside it (garbled discovery payloads in Home Assistant); after connections shorter than 60 s the next connect waits 5 s, doubling up to 60 s
- low heap (#71): the unit restarts when the free heap stays below `HEAP_RESTART_BELOW` (8192 bytes, 0 turns it off) for 5 minutes while the AC is off, not in the first hour after a boot; a software restart (this one, `set/reset`, an OTA flash) with the AC off no longer sets the fan to Auto, only a boot after a power cut or a crash does, and a heat target below 18 °C is carried over
- bad links (#71): a second restart when the largest free block stays below `HEAP_RESTART_URGENT_BELOW` (4096 bytes) for a minute, also with the AC on; the unit's own Wi-Fi resets while MQTT keeps failing come ever less often and no longer count as `WIFI_LOST`; discovery waits until a connection has held for 30 s, then sends one config every 250 ms; new diagnostic topics and discovery rows `MinFreeHeap`, `MaxFreeBlock`, `TcpOpen`, `TcpClosing`, `WifiJoins`, `WifiResets`
- outdoor device stays available while any group unit is connected (#29): its configs list every unit's `connected`, lowest hostname as `via_device`; `Group` reads `0` as soon as a unit connects
- vanes after the IR remote, Remote flag (#38, #39): `Vanes` shows the setting after a remote press too (no more `?`); new `Remote` topic is `On` when the remote made the last change; discovery adds `OpData/IU-FANSPEED`/`OpData/Tsetpoint` sensors (HA derives HI POWER/ECO from them)
- heating below 18 °C (#30): a heat target below 18 keeps the AC's setpoint at 18 and reaches the target via a shifted `set/Troom` (offset `HEAT_SHIFT_OFFSET`); `Tsetpoint` shows the target, `Troom` the room
- sweep (#33): `set/Troom`/`set/Tsetpoint` refuse non-numeric input, `set/Tsetpoint` refuses off-0.5-step values; `TOTAL-IU-RUN` publishes 0 too; `Tsetpoint` no longer double-publishes after a heat-shift ends; DS18x20-as-Troom publishes every step; debug texts moved to flash (~0.6 KB RAM)

**v2.8** (September 2023)
- when ds18x20 used and get disconnected, fallback to  IU temperature sensor by [glsf91](https://github.com/glsf91)
- added status and control 3D auto and vanes L/R (extended frame size (33) used like WF-RAC module). You have to enable this! [3d auto and vanes l/r seems possible over CNS #77](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/77) by [glsf91](https://github.com/glsf91) 
- added SRK35ZC-S to unsupported list [Addition to unsupported list #154](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/154) by [glsf91](https://github.com/glsf91)

**v2.7R4** (April 2023)
- changed setup WiFi connection to async; module starts already communicating with AC during WiFi setup and also during scanning when WiFI_SEARCHStrongestAP is used by [glsf91](https://github.com/glsf91)
- added CONTINUE_WITHOUT_MQTT; module keeps communicating with AC if MQTT is disconnected. See also description in SW-Configuration.md and [Question: why mhi_ac_ctrl_core.loop only when MQTT connected? #144](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/144) by [glsf91](https://github.com/glsf91)
- fix bug for publish list of access points by [glsf91](https://github.com/glsf91)
- added SRK71ZEA-S1 to unsupported list [Addition to unsupported list #143](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/143) by [glsf91](https://github.com/glsf91)
- added Web page [Webpage for accessing MQTT data #141](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/141) to integration list by [glsf91](https://github.com/glsf91)

**v2.7R3** (March 2023)
-  fix some compiler warnings by [glsf91](https://github.com/glsf91)
-  change sending MISO with faster refresh of data every 20s by [glsf91](https://github.com/glsf91)
-  avoid jitter with internal temperature sensor, now updating atmost every 5s by [glsf91](https://github.com/glsf91)
-  fix print wifi encryption type by [glsf91](https://github.com/glsf91)
-  skip not usable values for DB18B20 by [glsf91](https://github.com/glsf91)

**v2.7R2** (March 2023)
-  Added energy kWh from airco by [glsf91](https://github.com/glsf91).

**v2.7R1** (February 2023)
-  Fix for fan not showing 4 and Auto after powerdown AC [pull request #132](https://github.com/absalom-muc/MHI-AC-Ctrl/pull/132#) according to [issue #99](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/99#issuecomment-1407615341) by [glsf91](https://github.com/glsf91).

**v2.6** (January 2023)
- Fix of [Wifi reconnect takes too long #125](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/125)
- Typo related to the unit of TD fixed in MHI-AC-Ctrl-core.h and SW-Configuration.md

**v2.6R5** (December 2022, draft version)
- Added ROOM_TEMP_DS18X20_OFFSET for issue [Adding offset for external temperature sensor #119](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/119)

**v2.6R4** (December 2022, draft version)
- Added Enhance resolution of Tsetpoint according to [pull request #123](https://github.com/absalom-muc/MHI-AC-Ctrl/pull/123) by [glsf91](https://github.com/glsf91).

**v2.6R3** (December 2022, draft version)
- Added switch for Troom filtering to address [issue #82](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/82).

**v2.6R2** (August 2022, draft version)
- final implementation for fan control incl. 'Auto', see [issue](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/99). This is a breaking change, because in the past only the values 1, 2 , 3, 4 were supported for fan status and fan control. Now "Auto" was added.
- added temporary operating data "unknwon" to find out which functions are supported by SPI dependent on the indoor AC unit.

**v2.6R1** (August 2022, draft version)
- new implementation for fan control incl. 'Auto', see [issue](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/99)

**v2.5** (August 2022)
- release w/o changes


**v2.5R3** (June 2022, draft version)
- moved the functions for frequency measurement from MHI-AC-Ctrl.ino to support.cpp
- moved some MQTT init handling from MHI-AC-Ctrl.ino void setup() to MQTTloop()
- moved long previousMillis = millis to inside void loop() as static
- added parameter WiFI_SEARCH_FOR_STRONGER_AP_INTERVALL
- Reworked WiFi network re-scan function
- added work around for "not updating WiFi.status()", see https://github.com/esp8266/Arduino/issues/7432
- ICACHE_RAM_ATTR is deprecated, replaced by IRAM_ATTR
- removed switch ROOM_TEMP_MQTT in support.h, a Troom MQTT set command is always considered  


**v2.5R21** (December 2021, draft version)
- calculation of RETURN-AIR in MHI-AC-Ctrl.ino corrected
- Removed the option #define ROOM_TEMP_IU for adaption by the user in support.h. Now it is generated automatically when ROOM_TEMP_DS18X20 and ROOM_TEMP_MQTT are not defined
- Reworked WiFi network re-scan function
- increased resolution of Tsetpoint to 0.5°C

**v2.5R1** (November 2021, draft version)
- Version number now located in support.h, published once MQTT connection is available

**Versioning changed**

Released versions are availabe on the [release page](https://github.com/absalom-muc/MHI-AC-Ctrl/releases)
All other versions are draft. A new version ends with "R1", "R2"-postfix etc. before it is released w/o "R"-postfix, e.g. v2.5R1 => v2.5R2 => v2.5
For documentation updates usually no new version number is created.

**v2.3** (September 2021, draft version)
- for MHI_AC_Ctrl_Core::loop return value err_msg_timeout replaced by the more detailed return values err_msg_timeout_SCK_low and err_msg_timeout_SCK_high added
- output of the number of WiFi and MQTT lost since last reset
- output of the BSSID used for the WiFi connection
- use of the strongest WiFi access point (testing incomplete)
- option added to use the room temperature from DS18x20 sensor or from MQTT topic instead of AC IU sensor

**v2.2** (February 2021)
- PCB layout update to v2.2 allows to plug-in MHI-AC-Ctrl directly into the AC without using a cable

**v2.03** (July 2020)
- Functionality for POWERON_WHEN_CHANGING_MODE improved in MHI-AC-Ctrl.ino
- WiFi mode restricted to STA (no more AP) in support.cpp

**v2.02** (June 2020)
- Functionality for POWERON_WHEN_CHANGING_MODE enhanced, the according #define shifted to support.h

**v2.01** (June 2020)
- No functional changes
- Further reduction of memory usage
- Compiler warnings removed
- set-mechanism reworked
- SCK by SCK_PIN replaced according to [pull request 19](https://github.com/absalom-muc/MHI-AC-Ctrl/pull/19)
- Shift void MeasureFrequency() from support.cpp to MHI-AC-Ctrl-core.cpp

**v2.0** (June 2020)
- code refactored to allow simplified adaption for other frameworks (e.g. Tasmota, Home Assistant), main changes
	- MHI-AC-Ctrl-core separated according to [Issue #13](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/13)
	- Changeable defs for all topics and payload according to this [Pull request](https://github.com/absalom-muc/MHI-AC-Ctrl/pull/15)
- Option added to switch on the AC when the mode is changed according to [Issue #14](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/14)
- Added operating data THO-R1, THO-R2, THO-R3, THO-R1 and TD added
- Handling for operating data "PROTECTION-No" and "CT" corrected
- Output of the frame raw data is no longer supported
- MQTT.md replaced by [SW-Configuration.md](SW-Configuration.md)

**v1.4** (April 2020)
- Vanes MQTT status corrected
- Frequency measurement limits adapted, ESP is halted only when there is a toggle on MISO detected, results of the measurement will be published via MQTT
- some [operating data](https://github.com/absalom-muc/MHI-AC-Ctrl/blob/master/MQTT.md#mqtt-topics-related-to-operating-data) added (MQTT path changed)
- [error operating data](https://github.com/absalom-muc/MHI-AC-Ctrl/blob/master/MQTT.md#mqtt-topics-related-to-error-data) added
- reset via MQTT for ESP8266 added
- support of an external DS18x20

**v1.3** (March 2020)
- MHI-AC-Ctrl.h added
- Support of Mitsubishi's ZSK series by acceptance of additionally 0x6d as the first MOSI signature byte (SB0) according to [this issue](https://github.com/absalom-muc/MHI-AC-Ctrl/issues/6).
- MQTT authentication support added
- AC operating data are supported
- Outdoor temperature MQTT topic is shifted to operating data
- Frequency measurement of the signals to check correct connection of MHI-AC-Ctrl board to AC
- MQTT topic connection values changed from false/true to 0/1 to be aligned with the documentation

**v1.2** (January 2020)

- Mode setting corrected
- Vanes is now only published if DB0[7]=1 or DB1[7]=1, else last vanes change was via IR-RC (so not visible via SPI)
- Options for vanes MQTT values adapted, it is now 1,2,3,4,Swing (before it was 1..5)
- Data types of some variables adapted
- MQTT status will be published after broker was down
- Raw data publishing commented out to reduce the broker load (worst case 20/s)
- Remove leading space characters for MQTT room and outdoor temperature
- MQTT topic Runtime removed

**v1.1** (December 2019)

- Error code (DB4) added
 OTA is now also working when waiting for a MQTT connection

**v1.0** (December 2019)

- initial
