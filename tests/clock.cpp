#include "../apps/SeoulScroll/Clock.h"
#include <cassert>
#include <cstring>
using namespace seoul;

int main() {
  Clock c;
  char line[32];
  c.format(0,line);
  assert(!strcmp(line,"SYNC"));
  assert(!validTime(230229*1440) && !validTime(241300*1440));
  assert(validTime(240229*1440));
  c.receive(240229*1440,UINT32_MAX-10);
  c.format(1,line);
  assert(!strcmp(line,"2024-02-29 THU 00:00"));
  c.format(15000,line);
  assert(!strcmp(line,"SYNC"));
  c.receive(261231*1440+1439,0);
  c.format(0,line);
  assert(!strcmp(line,"2026-12-31 THU 23:59"));
  Scroll s;
  assert(s.begin("SYNC",80,true) && !s.replace(line,true));
  for(unsigned i=0;i<s.period();++i) assert(s.tick(i*80));
  const unsigned end=s.period()*80;
  assert(s.replace(line,true) && !s.tick(end-1) && s.tick(end));
  assert(s.position()==0);
  printf("Clock steps=%u cycle=%u ms\n",s.period(),s.period()*80);
  c.receive(270101*1440,100);
  c.format(100,line);
  assert(!strcmp(line,"2027-01-01 FRI 00:00"));
}
