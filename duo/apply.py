from pathlib import Path
import shutil
shutil.copyfile(Path(__file__).with_name("Trail.h"),"src/Trail.h")
def edit(path, changes):
    f=Path(path)
    s=f.read_text()
    for a,b in changes:
        if s.count(a)!=1: raise ValueError(a)
        s=s.replace(a,b)
    f.write_text(s)
edit("examples/companion_radio/MyMesh.cpp",[
('#include "MyMesh.h"', '#include "MyMesh.h"\n#include <Trail.h>'),
('void MyMesh::begin() {','void MyMesh::begin() {\n  trail::load();'),
('void MyMesh::loop() {','void MyMesh::loop() {\n  trail::tick();'),
# The phone may add a two-character request ID. Echo it on local replies only.
('if (!catCal::command(text, reply_buf) && !handleCommand(text, 0, reply_buf))', '''auto catLocal = [&]() -> bool {
      char* p = text;
      while (*p == ' ' || *p == '\\t') ++p;
      const char* tag = nullptr;
      if (strlen(p) > 3 && p[2] == '|') {
        tag = p;
        p += 3;
      }
      while (*p == ' ' || *p == '\\t') ++p;
      char* end = p + strlen(p);
      while (end > p && strchr(" \\t\\r\\n", end[-1])) --end;
      char saved = *end;
      *end = 0;
      char answer[160] = {};
      bool ok = trail::command(*this, self_id.pub_key, p, answer) || catCal::command(p, answer);
      *end = saved;
      if (ok) {
        if (tag) memcpy(reply_buf, tag, 3);
        strcpy(reply_buf + (tag ? 3 : 0), answer);
      }
      return ok;
    };
    if (!catLocal() && !handleCommand(text, 0, reply_buf))'''),
('  queueMessage(from, TXT_TYPE_PLAIN, pkt, sender_timestamp, NULL, 0, text);','''  trail::receive(*this,from.id.pub_key,text);
  queueMessage(from, TXT_TYPE_PLAIN, pkt, sender_timestamp, NULL, 0, text);'''),
('ContactInfo*  MyMesh::processAck(const uint8_t *data) {','''ContactInfo*  MyMesh::processAck(const uint8_t *data) {
  auto& duo=trail::st();
  if(duo.ack && !memcmp(data,&duo.ack,4)){
    duo.ack=0;
    trail::note("ACK rebut");
    return lookupContactByPubKey(duo.peer,32);
  }''')])
edit("src/helpers/ui/companion-new/UITask.cpp",[
('#include "target.h"', '#include "target.h"\n#include <Trail.h>'),
('    METEO,','    METEO,\n    DUO,\n    AUXILI,'),
('    if (_page == HomePage::METEO) {','''    if (_page==HomePage::DUO || _page==HomePage::AUXILI) {
      auto& ds=trail::st();
      bool help=_page==HomePage::AUXILI;
      display.setColor(UIColor::primary_txt);
      display.setTextSize(1);
      display.drawTextCentered(64,0,help?"SOS AL COMPANY":ds.share?"DUO  AUTO ON":"DUO  AUTO OFF");
      char line[40];
      trail::Point me;
      bool fix=trail::local(me);
      if(!ds.paired) strcpy(line,"Falta duo pair");
      else if(help) strcpy(line,fix?"GPS recent":"SENSE GPS");
      else if(!ds.have) strcpy(line,"Sense posicio remota");
      else if(!fix) strcpy(line,"Falta GPS local");
      else {
        double d;int az;
        trail::range(me,ds.other,d,az);
        if(d<5) strcpy(line,"<5 m");
        else if(d<1000) snprintf(line,sizeof line,"%.0fm %03d",d,az);
        else snprintf(line,sizeof line,"%.1fk %03d",d/1000,az);
        display.setTextSize(strlen(line)<=10?2:1);
      }
      display.drawTextCentered(64,13,line);
      display.setTextSize(1);
      if(!help && ds.have) snprintf(line,sizeof line,"N real / RX %lus",(unsigned long)((millis()-ds.rx)/1000));
      else strcpy(line,help?"Nomes al company":"Directe 0 salts");
      display.drawTextCentered(64,32,line);
      display.drawTextCentered(64,43,ds.status);
      display.drawTextCentered(64,55,help?(ds.armed?"Llarg per confirmar":"Llarg per preparar"):"Llarg: demana GPS");
      return 500;
    }
    if (_page == HomePage::METEO) {'''),
('    if (c == KEY_LEFT || c == KEY_PREV) {','''    if (_page==HomePage::AUXILI && c==KEY_ENTER) {
      auto& ds=trail::st();
      if(ds.armed && millis()-ds.arm<7000){
        ds.armed=false;
        trail::send(*_task->getMesh(),"SOS");
      }else if(ds.paired){ds.armed=true;ds.arm=millis();}
      return true;
    }
    trail::st().armed=false;
    if (_page==HomePage::DUO && c==KEY_ENTER) {
      trail::send(*_task->getMesh(),"ON?");
      return true;
    }
    if (c == KEY_LEFT || c == KEY_PREV) {'''),
('  if (buzzer.isPlaying())  buzzer.loop();','''  if(trail::st().ring){
    trail::st().ring=false;
    buzzer.play("Duo:d=8,o=6,b=150:c,g,c,g,4p,c,g,c,4g");
  }
  if (buzzer.isPlaying())  buzzer.loop();'''),
('void UITask::setCurrScreen(UIScreen* c) {','void UITask::setCurrScreen(UIScreen* c) {\n  trail::st().armed=false;')])
