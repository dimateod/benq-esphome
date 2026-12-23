#pragma once
#include <cstdint>
#include <string>

class BenqMonitor {
  enum Request { Idle, Power, Source } pending = Idle;
  uint32_t sent = 0, last_power = 0, last_source = 0, finished = 0;
  bool first = true, on = false, need_source = false, discard = false;
  unsigned misses = 0, source_misses = 0;
  std::string line;

 public:
  template<class Port, class Binary, class Text, class Link>
  void tick(uint32_t now, Port &port, Binary &power, Text &source, Link &link) {
    if (pending != Idle && now - sent >= 2000) {
      if (pending == Power) {
        if (++misses >= 3) {
          power.invalidate_state();
          source.publish_state("unknown");
          link.publish_state(false);
          on = false;
          misses = 3;
        }
      } else if (++source_misses >= 2) {
        source.publish_state("unknown");
        source_misses = 2;
      }
      pending = Idle;
      finished = now;
    }
    uint8_t c;
    for (int i=0; i<512 && port.available() && port.read_byte(&c); ++i) {
      if (pending == Idle) continue;
      if (c == '\r' || c == '\n') {
        line.clear();
        discard = false;
        continue;
      }
      if (discard) continue;
      if (line.empty() && c == '>') continue;
      if (line.size() >= 48 || c < 32 || c > 126) { discard = true; continue; }
      line += char(c);
      if (c != '#') continue;
      if (pending == Power && (line == "*POW=ON#" || line == "*POW=OFF#")) {
        bool next = line == "*POW=ON#";
        if (!next) {
          source.publish_state("unknown");
          source_misses = 0;
        }
        need_source = next && (!on || last_power - last_source >= 30000);
        on = next;
        power.publish_state(on);
        link.publish_state(true);
        misses = 0;
      } else if (pending == Source &&
                 (line == "*SOUR=HDMI#" || line == "*SOUR=HDMI1#" ||
                  line == "*SOUR=HDMI2#" || line == "*SOUR=HDMI3#")) {
        source.publish_state(line == "*SOUR=HDMI2#" ? "HDMI 2" :
                             line == "*SOUR=HDMI3#" ? "HDMI 3" : "HDMI 1");
        source_misses = 0;
      } else {
        discard = true;
        continue;
      }
      pending = Idle;
      finished = now;
    }
    if (pending != Idle || port.available() || (!first && now - finished < 300)) return;
    if (first || now - last_power >= 15000) {
      first = false;
      pending = Power;
      last_power = now;
    } else if (on && need_source) {
      pending = Source;
      last_source = last_power;
      need_source = false;
    } else return;
    sent = now;
    line.clear();
    discard = false;
    port.write_str(pending == Power ? "\r*pow=?#\r" : "\r*sour=?#\r");
  }
};
