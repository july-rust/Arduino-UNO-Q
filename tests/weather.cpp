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
  char line[32]="21:00";
  seoul::Observation w{0,-9,60,0};
  w.append(0,line);
  assert(!strcmp(line,"21:00 @ -0.9^C"));
}
