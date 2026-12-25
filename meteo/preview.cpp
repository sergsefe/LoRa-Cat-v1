#include <cassert>
#include "Meteo.h"
struct OLED {
  bool pixels[64][128] = {};
  void fillRect(int x, int y, int w, int h) {
    assert(x>=0 && y>=0 && x+w<=128 && y+h<=64);
    for(int j=y;j<y+h;++j) for(int i=x;i<x+w;++i) pixels[j][i]=true;
  }
};
int main(){
  uint8_t bytes[]={1,116,1,145,2,103,0,234,2,104,116,3,103,1,0,3,115,39,146};
  auto s=meteo::decode(LPPReader(bytes,sizeof bytes));
  assert(fabs(s.temp-23.4)<0.01 && s.humidity==58 && s.pressure==1013);
  OLED d;
  meteo::draw(d,s);
  puts("P1\n128 64");
  for(auto& row:d.pixels){ for(bool b:row) printf("%d ",b); puts(""); }
  uint8_t bmp[]={3,103,1,0,3,115,39,146};
  auto single=meteo::decode(LPPReader(bmp,sizeof bmp));
  assert(isnan(single.temp) && isnan(single.humidity) && single.pressure==1013);
  for(float t : (float[]){NAN,-40,-9.9f,-0.1f,0,9.9f,10,85})
    for(float h : (float[]){NAN,0,9,10,99.5f,100})
      for(float p : (float[]){NAN,300,999,1013,1100}){
        s.temp=t; s.humidity=h; s.pressure=p;
        meteo::draw(d,s);
      }
}
