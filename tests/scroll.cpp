#include "../apps/SeoulScroll/Scroll.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace seoul;
int main() {
  Scroll s;
  assert(!s.tick(0));
  assert(!strcmp(weekday(2026,12,30),"WED"));
  assert(!strcmp(weekday(2024,2,29),"THU"));
  assert(!strcmp(weekday(2000,1,1),"SAT"));
  Strip check;
  for (int d=1;d<=7;++d) assert(check.build(weekday(2026,12,d),upper));
  assert(s.begin("2026-12-30 WED","12:34","-3.5^C","SUNNY"));
  assert(!s.begin("?",nullptr,nullptr,nullptr));
  char overflow[101];
  memset(overflow,'0',100); overflow[100]=0;
  assert(!check.build(overflow,upper));
  uint32_t now=UINT32_MAX-20;
  assert(s.tick(now));
  for (int page=0;page<4;++page) {
    const unsigned n=s.durationSteps();
    printf("%s %u steps %u ms\n",s.weatherPage()?"Weather":"Clock",n,n*interval);
    assert(s.weatherPage()==bool(page%2));
    assert(n==(page%2?48:58));
    for (unsigned i=0;i<n;++i) {
      Frame old=s.frame();
      unsigned top=0,bottom=0;
      for (int x=0;x<13;++x) {
        assert(!old.pixels[4][x]);
        for (int y=0;y<4;++y) top+=old.pixels[y][x];
        for (int y=5;y<8;++y) bottom+=old.pixels[y][x];
      }
      assert(top && bottom);
      now+=interval;
      assert(!s.tick(now-1) && s.tick(now));
      if (i+1<n) for (int y=0;y<8;++y) for (int x=0;x<12;++x)
        assert(old.pixels[y][x+1]==s.frame().pixels[y][x]);
    }
  }
  assert(s.tick(now+500) && s.position()==1 && !s.tick(now+500));
  puts("PASS");
}
