#include "../apps/SeoulScroll/Scroll.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace seoul;

int main() {
  assert(!strcmp(weekday(2026,12,30),"WED"));
  assert(!strcmp(weekday(2024,2,29),"THU"));
  Strip strip;
  for (int d=1;d<=7;++d) assert(strip.build(weekday(2026,12,d)));
  const char* demo="2026-12-30 WED 12:34 @ -3.5^C";
  // Centered 13x8 frames sampled from the approved B B C C A B artwork.
  constexpr uint16_t reference[][8]={
    {0x0040,0x0208,0x00e0,0x01f0,0x05f4,0x00e0,0x0208,0x0040},
    {0x0000,0x00e0,0x01f0,0x07fc,0x0ffe,0x0ffe,0x07fc,0x0000},
    {0x0040,0x01f0,0x03f8,0x07fc,0x0ce6,0x0040,0x0048,0x0030},
    {0x00e0,0x01f0,0x00e0,0x01f0,0x05b4,0x03f8,0x03b8,0x01f0},
    {0x0070,0x00e0,0x01c0,0x03f8,0x0070,0x00e0,0x0180,0x0200},
    {0x0ff0,0x0000,0x01fe,0x0000,0x0ff0,0x0000,0x01fe,0x0000},
  };
  constexpr Weather tokens[]={Sun,Cloud,Rain,Snow,Storm,Fog};
  for (unsigned i=0;i<6;++i) {
    char token[]={tokens[i],0};
    Scroll preview;
    assert(strip.build(token) && strip.size<=width);
    assert(preview.begin(token,80));
    unsigned center=width-1-(width-strip.size)/2;
    for(unsigned step=0;step<=center;++step) assert(preview.tick(step*80));
    for(unsigned y=0;y<height;++y) for(unsigned x=0;x<width;++x)
      assert(preview.frame().pixels[y][x]==((reference[i][y]>>(12-x))&1));
  }
  assert(strip.build(demo,true) && strip.size+width==131);
  assert(strip.build("2026-12-30 WED 12:34 -3.5^C",true));
  for(unsigned i=0;i<strip.size;++i) assert((strip.data[i]&0x81)==0);
  Scroll s;
  assert(!s.tick(0) && s.begin(demo) && strip.build(demo));
  assert(!s.begin("?") && !s.begin(nullptr));
  assert(s.period()==strip.size+13);
  uint32_t now=UINT32_MAX-500;
  for (unsigned speed:speeds) {
    assert(s.tick(now) && s.showingLabel() && s.interval()==speed);
    for (unsigned x=0;x<13;++x) {
      unsigned lit=0;
      for (int y=1;y<=6;++y) lit+=s.frame().pixels[y][x];
      if (x==0 || x==12) assert(lit);
    }
    now+=labelMs;
    for (unsigned step=0;step<s.period();++step) {
      assert(!s.tick(now-1) && s.tick(now) && !s.showingLabel());
      assert(s.position()==step);
      for (int x=0;x<13;++x) {
        int i=int(step)+x-12;
        unsigned col=i>=0 && unsigned(i)<strip.size ? strip.data[i] : 0;
        for (int y=0;y<8;++y) assert(s.frame().pixels[y][x]==((col>>y)&1));

      }
      now+=speed;
    }
    printf("%u ms x %u = %u ms\n",speed,s.period(),speed*s.period());
  }
  assert(s.tick(now) && s.showingLabel() && s.interval()==100);
  assert(s.begin(demo,100) && s.tick(0) && !s.showingLabel());
  assert(s.tick(500) && s.position()==1 && !s.tick(500));
  assert(s.begin(demo,100));
  for (unsigned i=0;i<=3*s.period();++i) {
    assert(s.tick(i*100) && s.position()==i%s.period());
    assert(!s.showingLabel() && s.interval()==100 && !s.tick(i*100+99));
  }
  for (bool compact:{false,true}) {
    assert(s.begin(demo,80,compact) && strip.build(demo,compact));
    assert(strip.size+13==s.period());
    printf("Compact=%d steps=%u cycle=%u ms\n",compact,s.period(),80*s.period());
    for (unsigned i=0;i<=3*s.period();++i) {
      assert(s.tick(i*80) && !s.tick(i*80+79));
      assert(s.position()==i%s.period() && s.interval()==80 && !s.showingLabel());
      for (int x=0;x<13;++x) {
        const int k=int(s.position())+x-12;
        unsigned col=k>=0 && unsigned(k)<strip.size?strip.data[k]:0;
        for (int y=0;y<8;++y) assert(s.frame().pixels[y][x]==((col>>y)&1));
      }
    }
    assert(strip.build("-",compact) && strip.size==2);
    assert(strip.data[0]==8 && strip.data[1]==8);
    assert(strip.build("-3.5",compact) && strip.size==(compact?12:14));
    assert(strip.build("202",compact) && strip.size==(compact?11:14));
  }
  puts("PASS");
}
