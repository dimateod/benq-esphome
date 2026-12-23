#include "expanded.h"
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
using C = BenqControl;
const std::string powq="\r*pow=?#\r", srcq="\r*sour=?#\r", on="*POW=ON#", off="*POW=OFF#";
struct Rig {
  C c;
  Serial p;
  Binary power,link;
  Text source,input,status;
  void tick(uint32_t t,std::string in="",std::string tx=""){
    p.in=in;
    c.tick(t,p,power,source,link,input,status);
    assert(p.tx==tx);
    p.tx.clear();
  }
  void press(C::Action a,uint32_t t) {c.request(a,t,status);}
  Rig(bool running=false){
    tick(0,"",powq);
    tick(50,">*pow=?#\r\r\n*PO");
    tick(100,running?"W=ON#\r\n":"W=OFF#\r\n");
    if (running) {tick(400,"",srcq);tick(450,"*SOUR=HDMI3#");}
  }
  void start(C::Action a, std::string state, std::string expected){
    press(a,1000);tick(1000,"",powq);tick(1050,state);tick(1350,"",expected);
  }
};
int main(){
  Rig idle;
  idle.start(C::Off,off,"");
  assert(idle.status.value=="Already in requested state");
  idle.press(C::HDMI1,2000);idle.tick(2000,"",powq);idle.tick(2050,off);idle.tick(2500);
  assert(idle.status.value=="Blocked: projector off");
  Rig stale;
  stale.press(C::On,1000);stale.tick(1000,"",powq);stale.tick(3000);stale.tick(3500);
  assert(stale.status.value=="Blocked: no power reply");
  Rig boot;
  boot.start(C::On,off,"\r*pow=on#\r");
  boot.tick(1400,on);assert(boot.power.state==0);
  boot.tick(3350,"",powq);boot.tick(3400,off);
  boot.press(C::On,3600);boot.tick(3650);
  boot.tick(13350,"",powq);boot.tick(13400,on);
  assert(boot.power.state==1 && boot.status.value=="Confirmed");
  boot.tick(13700,"",srcq);
  Rig cool(true);
  cool.start(C::Off,on,"\r*pow=off#\r");
  cool.tick(1400,off);assert(cool.power.state==1);
  for(unsigned t=3350;t<93000;t+=10000){
    cool.tick(t,"",powq);cool.tick(t+2000);cool.press(C::On,t+2500);cool.tick(t+3000);
  }
  assert(cool.link.state==0 && cool.power.state==-1);
  cool.tick(93350,"",powq);cool.tick(93400,off);
  assert(cool.link.state==1 && cool.power.state==0 && cool.status.value=="Confirmed");
  for(int n=1;n<=3;++n) {
    Rig r(true);
    std::string suffix=n==1?"":std::to_string(n);
    r.start(static_cast<C::Action>(C::HDMI1+n-1),on,"\r*sour=hdmi"+suffix+"#\r");
    r.tick(1400,"*SOUR=HDMI#");assert(r.source.value=="HDMI 3");
    r.tick(3350,"",srcq);r.tick(3400,">*sour=?#\r\n*SOUR=HDMI"+suffix+"#");
    assert(r.status.value=="Confirmed" && r.input.value=="HDMI "+std::to_string(n));
  }
  Rig lost(true);
  lost.start(C::HDMI2,on,"\r*sour=hdmi2#\r");
  lost.tick(3350,"",srcq);lost.tick(5350);lost.tick(7350,"",srcq);lost.tick(9350);
  lost.tick(11350,"",srcq);lost.tick(13350);
  assert(lost.status.value=="Not confirmed" && lost.source.value=="unknown");
  Rig r(true);
  r.c.adjust(K_bri,"51",990,r.status);
  assert(r.status.value=="Blocked: setting unavailable");
  r.c.features.states[K_bri]="50";
  r.c.adjust(K_bri,"51",1000,r.status);
  r.c.adjust(K_vol,"1",1010,r.status);
  r.tick(1020,"",powq);r.tick(1050,on);
  r.tick(1350,"","\r*bri=51#\r");r.tick(1500,"*BRI=51#");
  r.tick(2150,"","\r*bri=?#\r");r.tick(2200,">*bri=?#\r\n*BR");
  r.tick(2300,"I=51#\r\n");r.tick(2750);assert(r.status.value=="Confirmed");
  assert(!allowed(K_vol,"21") && !allowed(K_bri,"51#\r*pow=off") && !allowed(K_error,"report"));
  Rig remote(true);
  remote.c.adjust(K_up,"",1000,remote.status);
  remote.tick(1000,"",powq);remote.tick(1050,on);remote.tick(1350,"","\r*up#\r");
  assert(remote.status.value=="Remote key sent");
  Features f;
  f.query(K_bri,0);
  for(auto bad:{"*BRI=?#","*CON=50#","*BRI=101#","*BRI=-#","*BRI=0"}) {
    f.rx=bad;assert(!f.decode());
  }
f.query(K_ltim,0); f.rx=">*ltim=?#\r\r\n*LTIM=7913#\r\n"; assert(f.decode());
f.query(K_lampm,0); f.rx=">*lampm=?#\r\r\n*LAMPM=ECO#\r\n"; assert(f.decode());
f.query(K_appmod,0); f.rx=">*appmod=?#\r\r\n*APPMOD=FILMMAKER#\r\n"; assert(f.decode());
f.query(K_mute,0); f.rx=">*mute=?#\r\r\n*MUTE=OFF#\r\n"; assert(f.decode());
f.query(K_vol,0); f.rx=">*vol=?#\r\r\n*VOL=19#\r\n"; assert(f.decode());
f.query(K_menu,0); f.rx=">*menu=?#\r\r\n*MENU=OFF#\r\n"; assert(f.decode());
f.query(K_sourmenu,0); f.rx=">*sourmenu=?#\r\r\n*SOURMENU=OFF#\r\n"; assert(f.decode());
f.query(K_bri,0); f.rx=">*bri=?#\r\r\n*BRI=50#\r\n"; assert(f.decode());
f.query(K_con,0); f.rx=">*con=?#\r\r\n*CON=50#\r\n"; assert(f.decode());
f.query(K_sharp,0); f.rx=">*sharp=?#\r\r\n*SHARP=0#\r\n"; assert(f.decode());
f.query(K_ct,0); f.rx=">*ct=?#\r\r\n*CT=NORMAL#\r\n"; assert(f.decode());
f.query(K_gamma,0); f.rx=">*gamma=?#\r\r\n*GAMMA=2.4#\r\n"; assert(f.decode());
f.query(K_asp,0); f.rx=">*asp=?#\r\r\n*ASP=AUTO#\r\n"; assert(f.decode());
f.query(K_vkeystone,0); f.rx=">*vkeystone=?#\r\r\n*VKEYSTONE=-5#\r\n"; assert(f.decode());
f.query(K_hkeystone,0); f.rx=">*hkeystone=?#\r\r\n*HKEYSTONE=0#\r\n"; assert(f.decode());
f.query(K_BC,0); f.rx=">*BC=?#\r\r\n*BC=OFF#\r\n"; assert(f.decode());
f.query(K_modelname,0); f.rx=">*modelname=?#\r\r\n*MODELNAME=W1800i#\r\n"; assert(f.decode());
f.query(K_sysfwversion,0); f.rx=">*sysfwversion=?#\r\r\n*SYSFWVERSION=1.02#\r\n"; assert(f.decode());
f.query(K_scalerfwversion,0); f.rx=">*scalerfwversion=?#\r\r\n*SCALERFWVERSION=1.17#\r\n"; assert(f.decode());
f.query(K_mcufwversion,0); f.rx=">*mcufwversion=?#\r\r\n*MCUFWVERSION=34.01-0.0.023#\r\n"; assert(f.decode());
f.query(K_ballastfwversion,0); f.rx=">*ballastfwversion=?#\r\r\n*BALLASTFWVERSION=0x9934#\r\n"; assert(f.decode());
f.query(K_baud,0); f.rx=">*baud=?#\r\r\n*BAUD=9600#\r\n"; assert(f.decode());
f.query(K_pp,0); f.rx=">*pp=?#\r\r\n*PP=FC#\r\n"; assert(f.decode());
f.query(K_Highaltitude,0); f.rx=">*Highaltitude=?#\r\r\n*HIGHALTITUDE=OFF#\r\n"; assert(f.decode());
f.query(K_tmp1,0); f.rx=">*tmp1=?#\r\r\n*TMP1=331#\r\n"; assert(f.decode());
f.query(K_fan1,0); f.rx=">*fan1=?#\r\r\n*FAN1=2100#\r\n"; assert(f.decode());
f.query(K_fan2,0); f.rx=">*fan2=?#\r\r\n*FAN2=1807#\r\n"; assert(f.decode());
f.query(K_fan3,0); f.rx=">*fan3=?#\r\r\n*FAN3=1694#\r\n"; assert(f.decode());
f.query(K_led,0); f.rx=">*led=?#\r\r\n*LED=PSGT--L--#\r\n"; assert(f.decode());
f.query(K_error,0); f.rx=">*error=report#\r\r\n\r\nSW Version:1.02\r\nMCU Version:0.0.023\r\nBallast Version:0x9934\r\nModelname:W1800i\r\nLamp Fail=0\r\nLampLit Fail=0\r\nLampOut Speed Error=0\r\nLampBlw Speed Error=0\r\nDMDIn Speed Error=0\r\nLampOut Speed Error=0\r\nLampOut Speed Error=0\r\nSensor1 Open Error=0\r\nSensor2 Open Error=0\r\nSensor1 Short Error=0\r\nSensor2 Short Error=0\r\nTemp1 Error=0\r\nTemp2 Error=0\r\nFANIC1 I2C Error=0\r\nFANIC2 I2C Error=0\r\nCW Error=0\r\nCW Spin Error=0\r\nBallast UART Error=0\r\nAbnormal Power Down=4\r\nFirst Burn_in Error Minustes=0\r\nLan Download Error=0\r\n\r\nRECORD"; assert(f.decode());
assert(f.states[K_error].find("Abnormal Power Down=4")!=std::string::npos);}
