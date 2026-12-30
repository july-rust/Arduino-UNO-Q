#include "../apps/SeoulScroll/Clock.h"
#include "../apps/SeoulScroll/Weather.h"
#include <cassert>

int main() {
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
  cycle("2027-01-01\tFRI 00:00");
  assert(display.period()==88);
  weather={2,-35,5400,now};
  cycle("2027-01-01\tFRI 00:00 / -3.5^C");
  puts("Integration PASS");
}
