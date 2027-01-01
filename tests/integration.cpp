#include "../apps/SeoulScroll/Schedule.h"

#include <cstring>
#include <cassert>
static void scheduleTest() {
  using namespace seoul;
  Schedule s;
  Clock c;
  const uint32_t start=0xfffffff0;
  assert(s.update(c,start)==Schedule::Normal);
  c.receive({20261231,0,start});
  unsigned shows=0;
  for (unsigned sec=0;sec<86400;++sec) {
    const auto mode=s.update(c,start+sec*1000);
    if (sec<19800 || sec>=84600) assert(mode==Schedule::Dark);
    else if (sec%3600<4) {
      assert(mode==Schedule::Fireworks);
      if (sec%3600==0) ++shows;
    } else assert(mode==Schedule::Normal);
  }
  assert(shows==18);
  assert(s.update(c,start+dayMs)==Schedule::Normal);
  char line[32];
  c.format(start+dayMs,line);
  assert(!strcmp(line,"SYNC"));
  c.receive({20261231,23*3600000,0});
  assert(s.update(c,0)==Schedule::Normal);
  c.receive({20261231,86399999,0});
  assert(s.update(c,1)==Schedule::Dark);
  assert(s.update(c,19800000)==Schedule::Dark);
  assert(s.update(c,19800001)==Schedule::Normal);
  assert(s.update(c,21600001)==Schedule::Fireworks);
  assert(s.update(c,21604000)==Schedule::Fireworks);
  assert(s.update(c,21604001)==Schedule::Normal);
  uint8_t pixels[104];
  for (int i=0;i<50;++i) {
    fireworks(pixels,i);
    unsigned lit=0;
    for (auto p:pixels) { assert(p<=5); lit+=p; }
    assert(lit);
  }
}
#include "../apps/SeoulScroll/Weather.h"
#include <cassert>

int main() {
  scheduleTest();
  using namespace seoul;
  Clock clock;
  Scroll display;
  Observation weather{0,9,20,0};
  char line[32];
  uint32_t now=0;
  assert(display.begin("SYNC",80,true));
  auto cycle=[&](const char* expected) {
    const unsigned steps=display.period();
    for (unsigned i=0;i<steps;++i,now+=80) {
      assert(display.tick(now) && display.position()==i);
      assert(!display.tick(now+79));
    }
    for (auto& row:display.frame().pixels)
      for (auto pixel:row) assert(!pixel);
    clock.format(now-80,line);
    weather.append(now-80,line);
    assert(!strcmp(line,expected));
    assert(display.replace(line,true));
  };
  cycle("SYNC");
  clock.receive({20261231,86390000,now});
  cycle("2026-12-31\tTHU 23:59 @ 0.9^C");
  assert(display.period()==125);
  cycle("2027-01-01\tFRI 00:00 @ 0.9^C");
  cycle("2027-01-01\tFRI 00:00 SYNC");
  assert(display.period()==112);
  weather={2,-35,5400,now};
  cycle("2027-01-01\tFRI 00:00 / -3.5^C");
  puts("Integration PASS");
}
