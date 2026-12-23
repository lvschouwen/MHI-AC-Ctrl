// The TCP socket under PubSubClient3 (fork #71).
//
// PubSubClient3 sends a PUBLISH header with the full length first and the
// payload after it in buffer-sized chunks. When WiFiClient::write() comes back
// short (the send buffer stayed full for the whole write timeout), the library
// returns false but keeps the connection open, and the next packet lands inside
// the unfinished one. A short write is therefore always fatal for the stream,
// whichever packet it was, so it is handled here and not at every call site:
// the connection is gone at once, and every later publish of the same burst
// fails immediately on connected() instead of waiting out its own timeout.
//
// stop() aborts too. WiFiClient::stop() closes gracefully, which leaves the
// unacknowledged data (up to 2 x MSS) with lwIP, retransmitting from the heap,
// long after the unit has moved on to a new connection. abort() still waits
// up to 300 ms for the acknowledgement, then frees it all. The broker sees a
// reset without a DISCONNECT, so it publishes the will, as intended.

#pragma once

#include <ESP8266WiFi.h>

class MqttSocket : public WiFiClient {
 public:
  using WiFiClient::stop;
  using WiFiClient::write;

  size_t write(const uint8_t* buf, size_t size) override {
    const size_t written = WiFiClient::write(buf, size);
    if (written != size) {
      Serial.printf_P(PSTR("MQTT: short write (%u of %u bytes), dropping the connection\n"), (unsigned)written,
                      (unsigned)size);
      abort();
    }
    return written;
  }

  void stop() override { abort(); }
};
