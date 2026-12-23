#pragma once
#include <cstdint>
#include <string>
#include "benq_features.h"

class BenqControl {
 public:
  enum Action { None, On, Off, HDMI1, HDMI2, HDMI3, Setting };
  Features features;
 private:
  enum Phase { Idle, Queued, Checking, Ready, Verifying } phase = Idle;
  enum Query { Quiet, Power, Source, Detail } pending = Quiet;
  Action target = None, last_input = None;
  bool readback_started = false, first = true, on = false, need_source = false, discard = false;
  unsigned misses = 0, source_misses = 0;
  uint32_t sent = 0, last_power = 0, last_source = 0, finished = 0, since = 0;
  std::string line;

  static const char *command(Action a) {
    switch (a) {
      case On: return "\r*pow=on#\r";
      case Off: return "\r*pow=off#\r";
      case HDMI1: return "\r*sour=hdmi#\r";
      case HDMI2: return "\r*sour=hdmi2#\r";
      case HDMI3: return "\r*sour=hdmi3#\r";
      default: return "";
    }
  }
  template<class Status> void complete(Status &status, const char *message) {
    phase = Idle;
    target = None;
    status.publish_state(message);
  }

 public:
  template<class Status> void request(Action a, uint32_t now, Status &status) {
    if (phase != Idle || a == None) return;
    if (first || misses || now - last_power > 20000) {
      status.publish_state("Blocked: no recent power reading");
      return;
    }
    target = a;
    phase = Queued;
    since = now;
    status.publish_state("Checking power");
  }

  template<class Status> void adjust(Key k, const std::string &v, uint32_t now, Status &status) {
    if(phase!=Idle || !allowed(k,v)) return;
    if(!on || misses) { status.publish_state("Blocked: projector not ready"); return; }
    if(k<field_count && features.states[k].empty()) {
      status.publish_state("Blocked: setting unavailable"); return;
    }
    request(Setting, now, status);
    if(phase==Queued) {features.wanted=k; features.value=v;}
  }

  template<class Port, class Binary, class Text, class Link, class Select, class Status>
  void tick(uint32_t now, Port &port, Binary &power, Text &source, Link &link,
            Select &input, Status &status) {
    auto clear_source = [&]() {
      source.publish_state("unknown");
      input.publish_state("Unconfirmed");
      source_misses = 0;
    };
    if (first) status.publish_state("Idle");
    if (phase != Idle && now - since >= (phase == Verifying ? (target >= HDMI1 ? 12000U : 150000U) : 5000U))
      complete(status, phase == Verifying ? "Not confirmed" : "Expired without sending");
    if (pending != Quiet && pending != Detail && now - sent >= 2000) {
      if (pending == Power) {
        if (++misses >= 3) {
          power.invalidate_state();
          clear_source();
          link.publish_state(false);
          features.clear_live=true;
          on = need_source = false;
          misses = 3;
        }
      } else if (++source_misses >= 2) clear_source();
      if (phase == Checking) complete(status, "Blocked: no power reply");
      pending = Quiet;
      finished = now;
    }
    uint8_t c;
    for (int i=0; i<512 && port.available() && port.read_byte(&c); ++i) {
      if (pending == Detail) {
        if(features.rx.size()<4096) features.rx+=char(c);
        continue;
      }
      if (pending == Quiet) continue;
      if (c == '\r' || c == '\n') {line.clear(); discard=false; continue;}
      if (discard || (line.empty() && c == '>')) continue;
      if (line.size() >= 48 || c < 32 || c > 126) {discard=true; continue;}
      line += char(c);
      if (c != '#') continue;
      if (pending == Power && (line == "*POW=ON#" || line == "*POW=OFF#")) {
        bool next = line == "*POW=ON#";
        need_source = next && (!on || last_power - last_source >= 30000);
        if(next && !on) {
          features.refresh();
          for(auto &state:features.states) state.clear();
        }
        if(!next && on) features.clear_live=true;
        on = next;
        if (!on) clear_source();
        power.publish_state(on);
        link.publish_state(true);
        misses = 0;
        bool matched = target == (on ? On : Off);
        if (phase == Checking) {
          if (matched) complete(status, "Already in requested state");
          else if (!on && target >= HDMI1) complete(status, "Blocked: projector off");
          else phase = Ready;
        } else if (phase == Verifying && matched) complete(status, "Confirmed");
      } else if (pending == Source &&
                 (line == "*SOUR=HDMI#" || line == "*SOUR=HDMI1#" ||
                  line == "*SOUR=HDMI2#" || line == "*SOUR=HDMI3#")) {
        Action actual = line == "*SOUR=HDMI2#" ? HDMI2 : line == "*SOUR=HDMI3#" ? HDMI3 : HDMI1;
        const char *label = actual == HDMI1 ? "HDMI 1" : actual == HDMI2 ? "HDMI 2" : "HDMI 3";
        if (actual != last_input) features.picture_changed();
        last_input = actual;
        source.publish_state(label);
        input.publish_state(label);
        source_misses = 0;
        if (phase == Verifying && target == actual) complete(status, "Confirmed");
      } else {discard=true; continue;}
      pending = Quiet;
      finished = now;
    }
    if (pending==Detail) {
      bool report=features.active==K_error;
      if(now-sent < (report ? 2300U : 600U)) return;
      bool ok=features.decode();
      if(!ok && now-sent < (report ? 2500U : 950U)) return;
#ifdef ESP_LOGW
      if(!ok && features.rx.find("*Block item#")==std::string::npos) ESP_LOGW("benq","Missing %s readback (%u bytes) %.80s",names[features.active],unsigned(features.rx.size()),features.rx.c_str());
#endif
      if(!ok) {features.states[features.active].clear(); features.changed=features.active;}
      if(phase==Verifying && target==Setting) {
        complete(status,!ok ? "No readback" : features.matches() ? "Confirmed" : "Setting not confirmed");
      }
      pending=Quiet;
      finished=now;
    }
    if (pending != Quiet || port.available() || (!first && now - finished < 300)) return;
    if (phase == Ready) {
      if(target==Setting) {
        auto cmd=features.write();
        if(cmd.empty() || (features.wanted<field_count && features.states[features.wanted].empty())) {complete(status,"Invalid option");return;}
        port.write_str(cmd.c_str());
        finished=now;
        if(features.wanted>=field_count) {
          features.polled[K_menu]=features.polled[K_sourmenu]=false;
          complete(status,"Remote key sent");
          return;
        }
        phase=Verifying;
        since=now;
        status.publish_state("Checking setting");
        return;
      }
      port.write_str(command(target));
      phase = Verifying;
      readback_started = false;
      since = finished = now;
      need_source = false;
      status.publish_state(target == Off ? "Shutdown sent, waiting for standby" :
                           target == On ? "Startup sent, waiting for power" : "Waiting for input");
      return;
    }
    if (phase == Queued) {
      phase = Checking;
      pending = Power;
    } else if (phase == Verifying) {
      if(target==Setting) {
        if(now-finished<800) return;
        pending=Detail;
        sent=now;
        auto cmd=features.query(features.wanted,now);
        port.write_str(cmd.c_str());
        return;
      }
      // Ignore write acknowledgements. Only a separate status query confirms a change.
      if (now - finished < 2000 || (readback_started &&
          now - sent < (target >= HDMI1 ? 3000U : 10000U))) return;
      readback_started = true;
      pending = target >= HDMI1 ? Source : Power;
    } else if (first || now - last_power >= 15000) pending = Power;
    else if (on && need_source) pending = Source;
    else {
      if(!on || misses || now-last_power>=12000 || now-finished<550) return;
      auto k=features.due(now);
      if(k==K_end) return;
      pending=Detail;
      sent=now;
      auto cmd=features.query(k,now);
      port.write_str(cmd.c_str());
      return;
    }
    if (pending == Power) last_power = now;
    else { last_source = last_power; need_source = false; }
    first = false;
    sent = now;
    line.clear();
    discard = false;
    port.write_str(pending == Power ? "\r*pow=?#\r" : "\r*sour=?#\r");
  }
};
inline BenqControl controller;
