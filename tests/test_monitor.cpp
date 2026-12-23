#include "monitor.h"
#include <cassert>
struct Serial {
 std::string in,tx;
 size_t available(){return in.size();}
 bool read_byte(uint8_t *v){*v=in[0];in.erase(0,1);return true;}
 void write_str(const char *s){assert(tx.empty());tx=s;}
};
struct Binary {
 int state=-1;
 void invalidate_state(){state=-1;}
 void publish_state(bool value){state=value;}
};
struct Text {std::string value;void publish_state(const char *s){value=s;}};
int main(){
 Serial p; Binary power,link; Text source; BenqMonitor m;
 auto tick=[&](uint32_t t,std::string in="",std::string expected=""){
   p.in=in;m.tick(t,p,power,source,link);assert(p.tx==expected);p.tx.clear();
 };
 std::string pow="\r*pow=?#\r",src="\r*sour=?#\r";
 tick(0,"*POW=ON#",pow);
 tick(50,">*pow=?#\r\r\n*PO");
 assert(power.state==-1);
 tick(100,"W=ON#\r\n");
 assert(power.state==1 && link.state==1);
 tick(400,"",src);
 tick(500,">*sour=?#\r\r\n*SOUR=HDMI3#\r\n");
 assert(source.value=="HDMI 3");
 tick(15000,"",pow);tick(15100,"*POW=ON#");tick(15500);
 tick(30000,"",pow);tick(30100,"*POW=ON#");tick(30400,"",src);
 tick(30450,"*SOUR=HDMI2#");assert(source.value=="HDMI 2");
 tick(45000,"",pow);tick(45100,"*POW=OFF#");
 assert(power.state==0 && source.value=="unknown");tick(45500);
 for(int t=60000;t<=90000;t+=15000){
   tick(t,"",pow);tick(t+50,">*pow=?#\r\n*SOUR=HDMI#\r\n*ERR#");tick(t+2000);
 }
 assert(power.state==-1 && link.state==0);
 tick(105000,"",pow);tick(105050,"*POW=ON#");tick(105350,"",src);
 tick(105400,"*SOUR=HDMI#");assert(source.value=="HDMI 1" && power.state==1);
 for(int t=120000;t<=165000;t+=15000){
   tick(t,"",pow);tick(t+50,"*POW=ON#");
   if(t==135000||t==165000){tick(t+350,"",src);tick(t+2350);}
 }
 assert(source.value=="unknown" && power.state==1);
}
