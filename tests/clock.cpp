#include "../apps/SeoulScroll/Clock.h"
#include <cassert>
#include <cstring>
using namespace seoul;

int main() {
  Clock c;
  char line[32];
  c.format(0,line);
  assert(!strcmp(line,"SYNC"));
  assert(!(Sample{20230229,0,0}.valid()));
  assert(!(Sample{20241300,0,0}.valid()));
  assert(!(Sample{20240229,86400000,0}.valid()));
  c.receive({20240228,86399990,UINT32_MAX-9});
  c.format(0,line);
  assert(!strcmp(line,"2024-02-29\tTHU 00:00"));
  c.format(dayMs-10,line);
  assert(!strcmp(line,"SYNC"));
  c.receive({20261231,86340000,0});
  c.format(0,line);
  assert(!strcmp(line,"2026-12-31\tTHU 23:59"));
  Scroll s;
  assert(s.begin("SYNC",80,true) && !s.replace(line,true));
  for(unsigned i=0;i<s.period();++i) assert(s.tick(i*80));
  const unsigned end=s.period()*80;
  assert(s.replace(line,true) && !s.tick(end-1) && s.tick(end));
  assert(s.position()==0);
  printf("Clock steps=%u cycle=%u ms\n",s.period(),s.period()*80);
  c.format(60000,line);
  assert(!strcmp(line,"2027-01-01\tFRI 00:00"));
  c.format(3660000,line);
  assert(!strcmp(line,"2027-01-01\tFRI 01:00"));
  Strip date,full,old;
  assert(date.build("2026-12-30",true));
  assert(full.build("2026-12-30\tWED 17:10",true));
  assert(old.build("2026-12-30 WED 17:10",true));
  assert(full.size+3==old.size && full.size+width==88);
  assert(!full.data[date.size] && !full.data[date.size+1] && full.data[date.size+2]);
  assert(!memcmp(full.data+date.size+2,old.data+date.size+5,full.size-date.size-2));
  puts("PASS");
}
