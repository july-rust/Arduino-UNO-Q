#pragma once
#include "Clock.h"

namespace seoul {
struct Schedule {
  enum Mode { Dark, Normal, Fireworks };
  uint32_t lastHour=0, start=0;
  bool playing=false;

  Mode update(Clock& clock,uint32_t now) {
    unsigned date;
    uint32_t ms;
    // Without a trusted time the normal scroll path renders SYNC.
    if (!clock.localTime(now,date,ms)) {
      playing=false;
      return Normal;
    }
    if (ms<330UL*60000 || ms>=1410UL*60000) {
      playing=false;
      return Dark;
    }
    const uint32_t hour=date*100UL+ms/3600000;
    if (ms%3600000<1000 && hour!=lastHour) {
      lastHour=hour;
      start=now;
      playing=true;
    }
    if (playing && hour==lastHour && now-start<4000) return Fireworks;
    playing=false;
    return Normal;
  }
};

inline void spark(uint8_t* pixels,int x,int y,int level) {
  if (x>=0 && x<13 && y>=0 && y<8 && pixels[y*13+x]<level)
    pixels[y*13+x]=level;
}

// Four staggered launches. Each trail opens into eight fading rays.
inline void fireworks(uint8_t* pixels,unsigned frame) {
  for (unsigned i=0;i<104;++i) pixels[i]=0;
  const int centers[]={3,9,5,8};
  for (int n=0;n<4;++n) {
    const int t=int(frame)-11*n, x=centers[n], y=2+n%2;
    if (t<0 || t>16) continue;
    if (t<5) {
      spark(pixels,x,7-t,5);
      spark(pixels,x,8-t,2);
      continue;
    }
    const int age=t-5, radius=1+age/3, fall=age*age/40;
    if (age<2) spark(pixels,x,y,5);
    for (int dx=-1;dx<=1;++dx)
      for (int dy=-1;dy<=1;++dy) {
        if (!dx && !dy) continue;
        const int r=dx && dy ? (radius*7+5)/10 : radius;
        spark(pixels,x+r*dx,y+r*dy+fall,5-age*4/11);
      }
  }
}
}
