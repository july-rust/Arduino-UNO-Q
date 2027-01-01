#include "../apps/SeoulScroll/Weather.h"
#include <cassert>
int main() {
  for (int i=0;i<6;++i) {
    char line[32]="2026-12-30\tWED 21:00";
    seoul::Observation w{i,-499,2,0xffffff00u};
    w.append(0,line);
    assert(line[21]=="@~/*!="[i] && !strcmp(line+22," -49.9^C"));
    seoul::Strip strip;
    assert(strip.build(line,true));
    char next[32]="SYNC";
    w.append(100,next);
    assert(!strcmp(next,"SYNC"));
    w.append(1744,next);
    assert(!w.valid());
  }
  seoul::Observation lost{-1,0,0,0};
  assert(lost.unavailable() && !lost.valid());
  assert(!(seoul::Observation{-1,1,0,0}.unavailable()));
  char early[32]="SYNC";
  lost.append(0,early);
  assert(!strcmp(early,"SYNC"));
  char timeOnly[32]="2027-01-01\tFRI 12:00";
  lost.append(0,timeOnly);
  assert(!strcmp(timeOnly,"2027-01-01\tFRI 12:00 SYNC"));
  char line[32]="21:00";
  seoul::Observation w{0,-9,60,0};
  w.append(0,line);
  assert(!strcmp(line,"21:00 @ -0.9^C"));
}
