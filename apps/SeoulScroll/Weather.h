#pragma once
#include "Scroll.h"
#include <stdio.h>
#include <string.h>

namespace seoul {
struct Observation {
  int icon, tenths, seconds;
  uint32_t tick;
  bool valid() const {
    return icon>=0 && icon<6 && tenths>=-500 && tenths<=500 &&
           seconds>0 && seconds<=5400;
  }
  bool unavailable() const {
    return icon==-1 && tenths==0 && seconds==0;
  }
  void append(uint32_t now,char (&line)[32]) {
    if (!valid() || now-tick>=uint32_t(seconds)*1000) {
      seconds=0;
      const size_t n=strlen(line);
      if (strcmp(line,"SYNC") && n+6<=sizeof line)
        memcpy(line+n," SYNC",6);
      return;
    }
    if (!strcmp(line,"SYNC")) return;
    const int t=tenths<0?-tenths:tenths;
    const size_t n=strlen(line);
    snprintf(line+n,sizeof line-n," %c %s%d.%d^C",
             icons[icon].token,tenths<0?"-":"",t/10,t%10);
  }
};
}
