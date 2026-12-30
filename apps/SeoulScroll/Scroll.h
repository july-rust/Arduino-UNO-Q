#pragma once
#include <stdint.h>

namespace seoul {
// Columns run left to right, bit zero is the top LED. A space separates fields.
struct Glyph { char code; uint8_t columns[5]; };
constexpr Glyph font[] = {
  {'0',{62,65,65,65,62}}, {'1',{66,127,64}}, {'2',{98,81,73,73,70}},
  {'3',{34,65,73,73,54}}, {'4',{24,20,18,127,16}}, {'5',{39,69,69,69,57}},
  {'6',{62,73,73,73,50}}, {'7',{1,97,17,9,7}}, {'8',{54,73,73,73,54}},
  {'9',{38,73,73,73,62}}, {'-',{8,8,8}}, {':',{36}}, {'.',{96,96}},
  {'+',{8,8,62,8,8}}, {'^',{2,5,2}}, {'C',{62,65,65,65,34}},
  {'S',{38,73,73,73,50}}, {'U',{63,64,64,64,63}}, {'N',{127,4,8,16,127}},
  {'Y',{3,4,120,4,3}}, {'O',{62,65,65,65,62}}, {'L',{127,64,64,64}},
  {'E',{127,73,73,65}}, {'A',{126,9,9,9,126}}, {'I',{65,127,65}},
  {'R',{127,9,25,41,70}}, {'W',{63,64,56,64,63}}, {'D',{127,65,65,34,28}},
  {'F',{127,9,9,1}}, {'G',{62,65,73,73,58}}
};

constexpr int width = 13, height = 8;
struct Frame { uint8_t pixels[height][width]; };
struct Strip {
  uint8_t data[384];
  unsigned size;
  bool build(const char* text) {
    size = 0;
    bool field = false;
    if (!text) return false;
    for (; *text; ++text) {
      if (*text == ' ') { field = true; continue; }
      const Glyph* glyph = nullptr;
      for (const auto& g : font) if (g.code == *text) { glyph = &g; break; }
      if (!glyph) return false;
      unsigned gap = size == 0 ? 0 : (field ? 5 : 1);
      unsigned n = 5;
      while (n && !glyph->columns[n-1]) --n;
      if (size + gap + n > sizeof(data)) return false;
      for (unsigned i=0; i<gap; ++i) data[size++] = 0;
      for (unsigned i=0; i<n; ++i) data[size++] = glyph->columns[i];
      field = false;
    }
    return size != 0;
  }
};

class Scroll {
  Strip strips[2]{};
  Frame frames[2]{};
  unsigned active = 0, front = 0, pos = 0;
  uint32_t last = 0;
  bool pending = false;
public:
  // Call from the same thread as tick. Reject bad input before replacing a queued strip.
  bool queue(const char* text) {
    Strip next{};
    if (!next.build(text)) return false;
    strips[1-active] = next;
    pending = true;
    return true;
  }
  unsigned period() const { return strips[active].size + width; }
  unsigned position() const { return pos; }
  Frame& frame() { return frames[front]; }
  bool tick(uint32_t now, uint32_t interval) {
    if (!interval || (!pending && !strips[active].size)) return false;
    if (strips[active].size) {
      uint32_t elapsed = now - last;
      if (elapsed < interval) return false;
      // Keep the original phase for small jitter. Never skip or burst after a stall.
      last = elapsed / interval > 1 ? now : last + interval;
      if (++pos == period()) pos = 0;
    } else last = now;
    if (!pos && pending) { active = 1-active; pending = false; }
    const Strip& strip = strips[active];
    Frame& back = frames[1-front];
    for (int x=0; x<width; ++x) {
      int index = int(pos) + x - width;
      uint8_t column = index >= 0 && unsigned(index) < strip.size ? strip.data[index] : 0;
      for (int y=0; y<height; ++y) back.pixels[y][x] = (column >> y) & 1;
    }
    front = 1-front;
    return true;
  }
};
}
