#pragma once
#include <string>
#include <cstdint>
#include <cstdlib>
#include <cctype>
inline bool in_range(const std::string &v, int low, int high) {
  if(v.empty() || v.size()>8) return false;
  size_t start = (v[0]=='-' || v[0]=='+') ? 1 : 0;
  if(start==v.size() || v.find_first_not_of("0123456789",start)!=std::string::npos) return false;
  int n=std::atoi(v.c_str());
  return n>=low && n<=high;
}
#include "keys.h"
inline std::string upper(std::string v) {
  for(char &c:v) c=std::toupper((unsigned char)c);
  return v;
}

struct Features {
  Key active=K_end, wanted=K_end, changed=K_end;
  std::string value, previous, rx;
  std::string states[field_count];
  uint32_t last[field_count]{};
  bool polled[field_count]{};
  unsigned next=0;
  bool clear_live=false;
  void refresh() { for(auto &p:polled) p=false; }
  void picture_changed() {
    for(unsigned i=0;i<field_count;i++) if(periods[i] && periods[i]<=60000) polled[i]=false;
  }
  Key due(uint32_t now) {
    for(unsigned n=0;n<field_count;n++) {
      unsigned i=next;
      next=(next+1)%field_count;
      if(!polled[i] || (periods[i] && now-last[i]>=periods[i])) return Key(i);
    }
    return K_end;
  }
  std::string query(Key k,uint32_t now) {
    polled[k]=true; last[k]=now; active=k; rx.clear();
    return std::string("\r*")+names[k]+(k==K_error?"=report#\r":"=?#\r");
  }
  std::string write() {
    if(!allowed(wanted,value)) return {};
    std::string cmd=std::string("\r*")+names[wanted];
    if(wanted<field_count) {previous=states[wanted];cmd+="="+value;}
    return cmd+"#\r";
  }
  // Recognize only the requested key. Echoes and error lines never confirm state.
  bool decode() {
    if(active>=field_count) return false;
    std::string v;
    if(active==K_error) {
      auto stop=rx.find("\r\nRECORD");
      if(stop==std::string::npos || rx.find("Lamp Fail=")==std::string::npos) return false;
      size_t pos=0;
      while(pos<stop) {
        size_t end=rx.find('\r',pos);
        if(end>stop) break;
        std::string row=rx.substr(pos,end-pos);
        size_t eq=row.find('=');
        if(eq!=std::string::npos && in_range(row.substr(eq+1),1,999999)) {
          if(!v.empty()) v+="; ";
          v+=row;
        }
        pos=rx.find_first_not_of("\r\n",end);
      }
      if(v.empty()) v="No nonzero counters";
      if(v.size()>220) v.resize(220);
    } else {
      auto prefix="*"+upper(names[active])+"=";
      auto pos=rx.rfind(prefix);
      if(pos==std::string::npos) return false;
      pos+=prefix.size();
      auto end=rx.find('#',pos);
      if(end==std::string::npos || end-pos>64 || end==pos) return false;
      v=rx.substr(pos,end-pos);
      if(v=="?" || v.find_first_of("*\r\n")!=std::string::npos) return false;
      for(unsigned char c:v) if(c<32 || c>126) return false;
      if(active>=K_vol && active<=K_sharp && (!allowed(active,v) || v=="+" || v=="-")) return false;
      if(active>=K_ltim && active<=K_fan3 && !in_range(v,0,9999999)) return false;
      if((active==K_vkeystone || active==K_hkeystone) && !in_range(v,-30,30)) return false;
      if(active>=K_mute && active<=K_BC && v!="ON" && v!="OFF") return false;
      if(active==K_pp) {
        if(v=="FC") v="Front ceiling";
        else if(v=="FT") v="Front table";
        else if(v=="RC") v="Rear ceiling";
        else if(v=="RE") v="Rear table";
      }
    }
    changed=active;
    states[active]=v;
    return true;
  }
  bool matches() const {
    if(wanted>=field_count || active!=wanted) return false;
    auto &actual=states[wanted];
    if(value=="+" || value=="-") {
      if(previous.empty()) return false;
      int delta=std::atoi(actual.c_str())-std::atoi(previous.c_str());
      return value=="+" ? delta>0 : delta<0;
    }
    return upper(value)==upper(actual);
  }
};
