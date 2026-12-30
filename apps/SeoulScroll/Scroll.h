#pragma once
#include <initializer_list>
#include <stdint.h>

namespace seoul {
constexpr unsigned width=13, height=8, interval=80;
struct Frame { uint8_t pixels[height][width]; };
struct Glyph { char code; uint8_t rows[4]; };
// Leftmost dot is bit 2. Narrow punctuation is trimmed on both sides.
constexpr Glyph upper[] = {
  {'0',{7,5,5,7}}, {'1',{6,2,2,7}}, {'2',{6,1,2,7}}, {'3',{6,3,1,6}},
  {'4',{5,5,7,1}}, {'5',{7,4,3,6}}, {'6',{6,4,7,7}}, {'7',{7,1,2,2}},
  {'8',{7,5,7,7}}, {'9',{7,7,1,7}}, {'-',{0,0,7,0}}, {'.',{0,0,0,2}},
  {'^',{3,3,0,0}}, {'C',{7,4,4,7}}, {'W',{5,5,7,5}}, {'E',{7,6,4,7}},
  {'D',{6,5,5,6}}, {'M',{5,7,5,5}}, {'O',{7,5,5,7}}, {'N',{5,7,7,5}},
  {'T',{7,2,2,2}}, {'U',{5,5,5,7}}, {'H',{5,7,5,5}}, {'F',{7,4,6,4}},
  {'R',{6,5,6,5}}, {'I',{7,2,2,7}}, {'S',{3,4,2,6}}, {'A',{2,5,7,5}}
};
constexpr Glyph lower[] = {
  {'1',{2,2,2}}, {'2',{3,2,6}}, {':',{2,0,2}}, {'3',{6,3,6}},
  {'4',{5,7,1}}, {'S',{6,2,3}}, {'U',{5,5,7}}, {'N',{5,7,5}}, {'Y',{5,2,2}}
};
struct Strip {
  uint8_t columns[96]{};
  unsigned size=0;
  template<unsigned N>
  bool build(const char* text, const Glyph (&font)[N]) {
    if (!text) return false;
    size=0;
    for (; *text; ++text) {
      if (size+4>sizeof columns) return false;
      if (*text==' ') {
        for (int i=0;i<3;++i) columns[size++]=0;
        continue;
      }
      const Glyph* glyph=nullptr;
      for (const auto& g:font) if (g.code==*text) glyph=&g;
      if (!glyph) return false;
      for (int bit=4;bit;bit>>=1) {
        unsigned col=0;
        for (int y=0;y<4;++y) if (glyph->rows[y]&bit) col|=1u<<y;
        if (col) columns[size++]=col;
      }
      columns[size++]=0;
    }
    return size>0;
  }
};
struct Page {
  Strip top, bottom;
  bool build(const char* a,const char* b) {
    return top.build(a,upper) && bottom.build(b,lower);
  }
};
inline const char* weekday(unsigned year,unsigned month,unsigned day) {
  // Gregorian calendar, valid dates only.
  static const unsigned offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
  static const char* names[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
  if (month<1 || month>12 || year==0) return nullptr;
  if (month<3) --year;
  return names[(year+year/4-year/100+year/400+offsets[month-1]+day)%7];
}
class Scroll {
  Page pages[2]{};
  Frame frames[2]{};
  unsigned front=0, index=0, step=0;
  bool started=false;
  uint32_t last=0;
public:
  bool begin(const char* date,const char* time,const char* temp,const char* weather) {
    Page clock{}, forecast{};
    if (!clock.build(date,time) || !forecast.build(temp,weather)) return false;
    pages[0]=clock;
    pages[1]=forecast;
    started=false;
    step=index=0;
    return true;
  }
  bool weatherPage() const { return index!=0; }
  unsigned position() const { return step; }
  unsigned durationSteps() const {
    const auto& p=pages[index];
    unsigned n=p.top.size>p.bottom.size?p.top.size:p.bottom.size;
    return n+3<48 ? 48 : n+3;
  }
  Frame& frame() { return frames[front]; }
  bool tick(uint32_t now) {
    if (!pages[0].top.size) return false;
    if (started) {
      const uint32_t delta=now-last;
      if (delta<interval) return false;
      last=delta>=2*interval ? now : last+interval;
      if (++step==durationSteps()) { step=0; index^=1; }
    } else { last=now; started=true; }
    const Page& p=pages[index];
    Frame& back=frames[front^1];
    for (unsigned x=0;x<width;++x) {
      uint8_t bits=0;
      for (const Strip* s : {&p.top,&p.bottom}) {
        const unsigned col=(step+x)%(s->size+3);
        if (col<s->size) bits|=s->columns[col]<<(s==&p.top?0:5);
      }
      for (unsigned y=0;y<height;++y) back.pixels[y][x]=(bits>>y)&1;
    }
    front^=1;
    return true;
  }
};
}
