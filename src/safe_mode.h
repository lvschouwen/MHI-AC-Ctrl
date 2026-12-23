// Crash-loop safe mode on the unit (fork #23): the glue around
// lib/mhi_pure/mhi_safe_mode. The reset reason and three words
// of RTC user memory go in, the decision comes out. Nothing here blocks, loops
// or touches the network. safe_mode.cpp also defines the core's crash hook,
// custom_crash_callback(), which marks the record at every software crash.

#pragma once

#include <stdint.h>

bool safe_mode_boot();                             // first thing in setup(), after Serial.begin(): true starts safe mode
void safe_mode_clear_after_boot(uint32_t now_ms);  // every normal loop() pass: at 120 s uptime, once, the crash count goes back to 0
uint8_t safe_mode_entries();                       // boots into safe mode since power-on: the SafeMode topic
void safe_mode_test_crash();                       // set/reset crash: one deliberate CPU exception, reset reason 2 (spec §1.5)

// Crash details (fork #25): the crash hook also stores rst_info in RTC.
void crash_info_boot();                            // in setup() on a normal boot: reads and clears the record
void crash_info_note_status(int status, int value);  // every AC status: keeps the last power, mode, setpoint and room byte for the crash record (fork #61)
const char* crash_info_json();                     // the CrashInfo payload, {"exccause":-1} without a crash

// Across a restart the firmware chooses (fork #71): low heap, set/reset, OTA.
bool soft_restarted();                             // this boot follows ESP.restart(), so the AC kept its power
void heat_target_save(uint32_t word);              // right before the restart: mhi_heat_shift_pack()
uint32_t heat_target_take();                       // in setup(): that word once, 0 after any other kind of boot
