#pragma once
#include <stdint.h>

namespace seoul {
constexpr unsigned width=13, height=8;
struct Frame { uint8_t pixels[height][width]; };
struct Glyph { char code; uint8_t rows[6]; };
// Each hex digit is one row, most significant dot on the left.
constexpr Glyph font[]={
  {'0',{6,9,9,9,9,6}}, {'1',{2,6,2,2,2,7}}, {'2',{6,9,1,2,4,15}},
  {'3',{14,1,6,1,9,6}}, {'4',{2,6,10,15,2,2}}, {'5',{15,8,14,1,9,6}},
  {'6',{6,8,14,9,9,6}}, {'7',{15,1,2,2,4,4}}, {'8',{6,9,6,9,9,6}},
  {'9',{6,9,9,7,1,6}}, {'-',{0,0,3,0,0,0}}, {':',{0,1,0,0,1,0}},
  {'.',{0,0,0,0,0,1}}, {'^',{2,5,2,0,0,0}}, {'C',{7,8,8,8,8,7}},
  {'W',{9,9,9,9,15,9}}, {'E',{15,8,14,8,8,15}}, {'D',{14,9,9,9,9,14}},
  {'M',{9,15,15,9,9,9}}, {'O',{6,9,9,9,9,6}}, {'N',{9,13,13,11,11,9}},
  {'T',{15,2,2,2,2,2}}, {'U',{9,9,9,9,9,6}}, {'H',{9,9,15,9,9,9}},
  {'F',{15,8,14,8,8,8}}, {'R',{14,9,14,10,9,9}}, {'I',{15,2,2,2,2,15}},
  {'S',{7,8,6,1,1,14}}, {'A',{6,9,9,15,9,9}}, {'Y',{9,9,5,2,2,2}}
};
constexpr Glyph narrowDigits[]={
  {'0',{7,5,5,5,5,7}}, {'1',{2,6,2,2,2,7}}, {'2',{6,1,1,2,4,7}},
  {'3',{6,1,2,1,1,6}}, {'4',{5,5,5,7,1,1}}, {'5',{7,4,6,1,1,6}},
  {'6',{3,4,6,5,5,2}}, {'7',{7,1,1,2,2,2}}, {'8',{2,5,2,5,5,2}},
  {'9',{2,5,5,3,1,6}},
};
inline const char* weekday(unsigned year,unsigned month,unsigned day) {
  // Gregorian calendar, valid dates only.
  static const unsigned offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
  static const char* names[]={"SUN","MON","TUE","WED","THU","FRI","SAT"};
  if (month<1 || month>12 || year==0) return nullptr;
  if (month<3) --year;
  return names[(year+year/4-year/100+year/400+offsets[month-1]+day)%7];
}

// Weather tokens are internal. Rows are right-aligned, with the leftmost dot at bit (columns - 1).
enum Weather : char { Sun='@', Cloud='~', Rain='/', Snow='*', Storm='!', Fog='=' };
struct Icon { Weather token; uint8_t columns; uint16_t rows[8]; };
constexpr Icon icons[]={
  {Sun, 9, {0x010,0x082,0x038,0x07c,0x17d,0x038,0x082,0x010}}, // B
  {Cloud, 11, {0x000,0x070,0x0f8,0x3fe,0x7ff,0x7ff,0x3fe,0x000}}, // B
  {Rain, 11, {0x020,0x0f8,0x1fc,0x3fe,0x673,0x020,0x024,0x018}}, // C
  {Snow, 9, {0x038,0x07c,0x038,0x07c,0x16d,0x0fe,0x0ee,0x07c}}, // C
  {Storm, 8, {0x00e,0x01c,0x038,0x07f,0x00e,0x01c,0x030,0x040}}, // A
  {Fog, 11, {0x7f8,0x000,0x0ff,0x000,0x7f8,0x000,0x0ff,0x000}}, // B
};

struct Strip {
  uint8_t data[256]{};
  unsigned size=0;
  bool build(const char* text, bool narrow=false) {
    size=0;
    if (!text) return false;
    unsigned field=0;
    for (; *text; ++text) {
      if (*text==' ' || *text=='\t') { field=*text=='\t'?2:5; continue; }
      const Glyph* g=nullptr;
      for (const auto& item:font) if (item.code==*text) { g=&item; break; }
      if (narrow && *text>='0' && *text<='9') g=&narrowDigits[*text-'0'];
      const Icon* icon=nullptr;
      for (const auto& item:icons) if (item.token==*text) icon=&item;
      if (!g && !icon) return false;
      unsigned gap=size ? (field?field:1) : 0;
      if (size+gap+(icon?icon->columns:4)>sizeof data) return false;
      for (unsigned i=0;i<gap;++i) data[size++]=0;
      field=0;
      if (icon) {
        for (unsigned bit=1u<<(icon->columns-1);bit;bit>>=1) {
          uint8_t col=0;
          for (unsigned y=0;y<8;++y)
            if (icon->rows[y]&bit) col|=1u<<y;
          data[size++]=col;
        }
        continue;
      }
      for (int bit=8;bit;bit>>=1) {
        uint8_t col=0;
        for (unsigned y=0;y<6;++y)
          if (g->rows[y]&bit) col|=1u<<(y+1);
        if (col) data[size++]=col;
      }
    }
    return size!=0;
  }
};
constexpr unsigned speeds[]={100,120,140,160};
constexpr unsigned labelMs=1600;
class Scroll {
  Strip strip{}, labels[4]{};
  Frame frames[2]{};
  unsigned front=0, step=0, mode=0, fixed=0;
  uint32_t last=0;
  bool started=false, label=false;
public:
  bool begin(const char* text,unsigned fixedMs=0, bool narrow=false) {
    Strip next{};
    if (!next.build(text,narrow)) return false;
    const char* names[]={"100","120","140","160"};
    for (unsigned i=0;i<4;++i)
      if (!labels[i].build(names[i]) || labels[i].size>width) return false;
    strip=next;
    fixed=fixedMs;
    mode=step=0;
    label=!fixed;
    started=false;
    return true;
  }
  bool replace(const char* text,bool narrow) {
    Strip next{};
    if (step+1!=period() || !next.build(text,narrow)) return false;
    strip=next;
    step=period()-1;
    return true;
  }
  unsigned interval() const { return fixed?fixed:speeds[mode]; }
  bool showingLabel() const { return label; }
  unsigned position() const { return step; }
  unsigned period() const { return strip.size+width; }
  Frame& frame() { return frames[front]; }
  bool tick(uint32_t now) {
    if (!strip.size) return false;
    if (started) {
      const uint32_t delta=now-last;
      const uint32_t wait=label?labelMs:interval();
      if (delta<wait) return false;
      last=delta/wait>=2 ? now : last+wait;
      if (label) label=false;
      else if (++step==period()) {
        step=0;
        if (!fixed) { mode=(mode+1)%4; label=true; }
      }
    } else { started=true; last=now; }
    const Strip& line=label?labels[mode]:strip;
    const int offset=label?-int((width-line.size)/2):int(step)+1-int(width);
    Frame& back=frames[front^1];
    for (unsigned x=0;x<width;++x) {
      const int i=offset+int(x);
      uint8_t bits=i>=0 && unsigned(i)<line.size ? line.data[i] : 0;
      for (unsigned y=0;y<height;++y) back.pixels[y][x]=(bits>>y)&1;
    }
    front^=1;
    return true;
  }
};
}
