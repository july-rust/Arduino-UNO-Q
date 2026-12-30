#pragma once
#include "Scroll.h"
#include <stdio.h>

namespace seoul {
constexpr uint32_t dayMs=86400000;
inline unsigned monthDays(unsigned year,unsigned month) {
  const unsigned days[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
  return days[month]+(month==2 && year%4==0);
}

struct Sample {
  int date,ms;
  uint32_t tick;
  bool valid() const {
    const unsigned month=date/100%100,day=date%100;
    return date>=20200101 && date<=20991231 && month>=1 && month<=12 &&
           day>=1 && day<=monthDays(date/10000,month) && ms>=0 && ms<int(dayMs);
  }
};

class Clock {
  Sample base{};
public:
  void receive(Sample s) {
    if (s.valid()) base=s;
  }
  void format(uint32_t now,char (&line)[32]) {
    const uint32_t elapsed=now-base.tick;
    if (elapsed>=dayMs) base.date=0;
    if (!base.date) {
      snprintf(line,sizeof line,"SYNC");
      return;
    }
    unsigned y=base.date/10000,m=base.date/100%100,d=base.date%100;
    const uint32_t local=base.ms+elapsed;
    if (local>=dayMs && ++d>monthDays(y,m)) {
      d=1;
      if (++m>12) { m=1; ++y; }
    }
    const unsigned minute=local%dayMs/60000;
    snprintf(line,sizeof line,"%04u-%02u-%02u\t%s %02u:%02u",
             y,m,d,weekday(y,m,d),minute/60,minute%60);
  }
};
}
