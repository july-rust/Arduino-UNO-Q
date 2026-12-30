#include "../apps/SeoulScroll/Scroll.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace seoul;
int main() {
  Strip strip{};
  assert(strip.build("1: 0") && strip.size == 15);
  assert(strip.data[3]==0 && strip.data[4]==36 && strip.data[10]==62);
  for (unsigned i=5; i<10; ++i) assert(strip.data[i]==0);
  assert(strip.build("2026-12-30 12:34 SUNNY -3.5^C"));
  assert(strip.size+width==161);
  printf("Demo: %u steps\n",strip.size+width);
  for (unsigned ms=40; ms<=80; ms+=10) {
    Scroll demo;
    assert(demo.queue("2026-12-30 12:34 SUNNY -3.5^C"));
    for (unsigned step=0; step<=161; ++step) {
      assert(demo.tick(step*ms,ms));
      assert(demo.position()==step%161);
      for (int x=0; x<width; ++x) {
        int column=int(step%161)+x-width;
        int bits=column>=0 && unsigned(column)<strip.size ? strip.data[column] : 0;
        for (int y=0; y<height; ++y)
          assert(demo.frame().pixels[y][x]==((bits>>y)&1));
      }
    }
    Scroll s;
    uint32_t t = UINT32_MAX-22;
    assert(!s.tick(t,ms) && !s.queue(nullptr) && !s.queue("  "));
    assert(s.queue("1") && !s.tick(t,0) && s.tick(t,ms));
    assert(s.period()==16 && s.queue("0") && !s.queue("?"));
    char overflow[100];
    memset(overflow,'8',99); overflow[99]=0;
    assert(!s.queue(overflow));
    Frame zero{};
    assert(!memcmp(&s.frame(),&zero,sizeof zero));
    for (int i=1; i<=16; ++i) {
      Frame prev=s.frame();
      t+=ms;
      assert(!s.tick(t-1,ms) && s.tick(t,ms));
      for (int y=0;y<height;++y) {
        for (int x=1;x<width;++x) assert(prev.pixels[y][x]==s.frame().pixels[y][x-1]);
        if (i==1) assert(s.frame().pixels[y][12]==((66>>y)&1));
      }
    }
    assert(s.period()==18 && !memcmp(&s.frame(),&zero,sizeof zero));
    assert(s.tick(t+ms*4,ms) && s.position()==1 && !s.tick(t+ms*4,ms));
  }
  puts("PASS");
}
