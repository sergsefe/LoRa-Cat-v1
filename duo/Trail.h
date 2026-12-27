#pragma once
#include <Preferences.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace trail {
struct Point { double lat, lon; };
inline bool valid(Point a) {
  return isfinite(a.lat) && isfinite(a.lon) && fabs(a.lat)<=90 && fabs(a.lon)<=180;
}
inline void range(Point a, Point b, double &meters, int &az) {
  const double k=0.017453292519943295;
  double x=a.lat*k, y=b.lat*k, dl=(b.lon-a.lon)*k;
  double h=pow(sin((y-x)/2),2)+cos(x)*cos(y)*pow(sin(dl/2),2);
  meters=12742000.*asin(sqrt(fmin(1.,fmax(0.,h))));
  az=(360+lround(atan2(sin(dl)*cos(y),cos(x)*sin(y)-sin(x)*cos(y)*cos(dl))/k))%360;
}
inline bool parse(const char *p, Point& a) {
  char *end;
  a.lat=strtod(p,&end);
  if(end==p || *end!=',') return false;
  p=end+1;
  a.lon=strtod(p,&end);
  return end!=p && !*end && valid(a);
}
inline bool key(const char* p,uint8_t* out) {
  if(strlen(p)!=64) return false;
  for(int i=0;i<64;i++){
    char c=p[i];
    int v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
    if(v<0)return false;
    if(i%2)out[i/2]|=v;else out[i/2]=v<<4;
  }
  return true;
}
struct State {
  uint8_t peer[32]={};
  bool paired=false,share=false,ring=false,have=false,armed=false,replied=false;
  uint32_t rx=0,arm=0,last=0,ack=0,tx=0;
  Point other={};
  char status[22]="";
  bool match(const uint8_t* id) const {return paired&&!memcmp(peer,id,32);}
};
inline State& st(){static State x;return x;}
inline void note(const char *s){snprintf(st().status,sizeof st().status,"%s",s);}
inline void load(){
  Preferences n;
  if(n.begin("cat-trail",true)){
    st().paired=n.getBytes("peer",st().peer,32)==32;
    n.end();
  }
}
inline bool save(const uint8_t *id){
  Preferences n;
  if(!n.begin("cat-trail",false))return false;
  bool ok=id?n.putBytes("peer",id,32)==32:n.clear();
  n.end();
  if(ok){st()=State();if(id){memcpy(st().peer,id,32);st().paired=true;}}
  return ok;
}
inline bool local(Point& a){
  auto g=sensors.getLocationProvider();
  if(!g||!g->isGpsOn()||!g->hasValidFix()||g->getLastFixAge()>60)return false;
  a={g->getLatitude()/1e6,g->getLongitude()/1e6};
  return valid(a);
}
inline void tick(){
  State& s=st();
  uint32_t now=millis();
  if(s.armed && now-s.arm>=7000)s.armed=false;
  if(s.have && now-s.rx>=300000)s.have=false;
  if(s.ack && now-s.tx>=60000){s.ack=0;note("Sense ACK");}
}
inline bool send(BaseChatMesh& mesh,const char* type){
  State& s=st();
  auto dst=s.paired?mesh.lookupContactByPubKey(s.peer,32):nullptr;
  if(!dst){note("Falta contacte");return false;}
  char buf[86];
  Point a;
  if(!strcmp(type,"ON?")) strcpy(buf,"LC1 ON?");
  else if(local(a))snprintf(buf,sizeof buf,"LC1 %s %.6f,%.6f",type,a.lat,a.lon);
  else if(!strcmp(type,"SOS"))strcpy(buf,"LC1 SOS SENSE GPS");
  else {note("Sense GPS recent");return false;}
  uint32_t ack=0,ms=0;
  // Never edit the saved path. A zero-length route is direct.
  ContactInfo direct=*dst;
  direct.out_path_len=0;
  if(mesh.sendMessage(direct,rtc_clock.getCurrentTimeUnique(),0,buf,ack,ms)==MSG_SEND_FAILED){
    note("Error de tramesa");return false;
  }
  s.ack=ack;s.tx=millis();
  note(strstr(buf,"SENSE")?"SOS sense GPS":"En cua, espera ACK");
  return true;
}
inline void receive(BaseChatMesh& mesh,const uint8_t* id,const char* text){
  State& s=st();
  if(!s.match(id))return;
  if(!strcmp(text,"LC1 ON?")){
    if(s.share&&(!s.replied||uint32_t(millis()-s.last)>=30000)){
      s.last=millis();s.replied=true;
      uint32_t a=s.ack,t=s.tx;
      char previous[22];strcpy(previous,s.status);
      send(mesh,"POS");
      s.ack=a;s.tx=t;note(previous);
    }
    return;
  }
  bool sos=!strncmp(text,"LC1 SOS ",8);
  if(!sos && strncmp(text,"LC1 POS ",8))return;
  Point a;
  if(parse(text+8,a)){s.other=a;s.have=true;s.rx=millis();}
  else if(sos && !strcmp(text+8,"SENSE GPS"))s.have=false;
  else return;
  if(sos){s.ring=true;note(s.have?"SOS rebut":"SOS sense GPS");}
}
inline bool command(BaseChatMesh& mesh,const uint8_t* self,const char* cmd,char* out){
  if(strncmp(cmd,"duo ",4))return false;
  cmd+=4;
  State& s=st();tick();
  if(!strcmp(cmd,"id")){
    for(int i=0;i<32;i++)sprintf(out+i*2,"%02x",self[i]);
  }else if(!strncmp(cmd,"pair ",5)){
    uint8_t id[32];
    if(!key(cmd+5,id)||!memcmp(id,self,32)||!mesh.lookupContactByPubKey(id,32))strcpy(out,"Error: contacte o clau");
    else strcpy(out,save(id)?"OK. Auto OFF":"Error NVS");
  }else if(!strcmp(cmd,"clear"))strcpy(out,save(nullptr)?"OK":"Error NVS");
  else if(!strcmp(cmd,"test")){s.ring=true;strcpy(out,"Prova local. Sense TX");}
  else if(!strcmp(cmd,"off")){s.share=false;strcpy(out,"Auto OFF");}
  else if(!s.paired)strcpy(out,"Falta duo pair");
  else if(!strcmp(cmd,"on")){s.share=true;strcpy(out,"Auto ON fins reinici");}
  else if(!strcmp(cmd,"get")||!strcmp(cmd,"send")||!strcmp(cmd,"sos CONFIRMA")){
    send(mesh,!strcmp(cmd,"get")?"ON?":!strcmp(cmd,"send")?"POS":"SOS");
    strcpy(out,s.status);
  }else if(!strcmp(cmd,"map")){
    Point a;
    if(!s.have||!local(a))strcpy(out,"Falten posicions recents");
    else snprintf(out,155,"%.6f,%.6f %.6f,%.6f",a.lat,a.lon,s.other.lat,s.other.lon);
  }else if(!strcmp(cmd,"status")){
    snprintf(out,155,"%02x%02x%02x%02x Auto %s %s",s.peer[0],s.peer[1],s.peer[2],s.peer[3],s.share?"ON":"OFF",s.status);
  }else strcpy(out,"duo id/pair/on/off/get/send/status/map/test/clear");
  return true;
}
}
