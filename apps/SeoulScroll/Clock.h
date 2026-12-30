#pragma once
#include "Scroll.h"
#include <stdio.h>

namespace seoul {
// YYMMDD * 1440 + minute of day, for 2020..2099.
inline bool validTime(int v) {
  if (v<200101*1440 || v>=1000000*1440) return false;
  const int date=v/1440, m=date/100%100, d=date%100;
  const int days[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
  return m>=1 && m<=12 && d>=1 && d<=days[m]+(m==2 && date/10000%4==0);
}

class Clock {
  int stamp=0;
  uint32_t received=0;
public:
  void receive(int value,uint32_t now) {
    stamp=value;
    received=now;
  }
  void format(uint32_t now,char (&line)[32]) {
    if (now-received>=15000) stamp=0;
    if (!stamp) {
      snprintf(line,sizeof line,"SYNC");
      return;
    }
    const unsigned date=stamp/1440, minute=stamp%1440;
    const unsigned y=2000+date/10000,m=date/100%100,d=date%100;
    snprintf(line,sizeof line,"%04u-%02u-%02u %s %02u:%02u",
             y,m,d,weekday(y,m,d),minute/60,minute%60);
  }
};
}
