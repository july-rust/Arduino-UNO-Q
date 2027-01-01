#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Compile the actual power path with a clock, active-low pins and a frame spy.
cat > "$tmp/display.cpp" <<'CPP'
#include <atomic>
#include <cassert>
#include <algorithm>
#include "PowerStatus.h"
enum { LED4_R, LED4_G, LED4_B, LOW=0, HIGH=1 };
int pins[3]={1,1,1};
uint32_t now=0xfffffc00;
uint32_t millis() { return now; }
void delay(unsigned ms) { now+=ms; }
void digitalWrite(int pin,int level) { pins[pin]=level; }
struct Matrix {
  int calls=0, lit=0;
  void draw(uint8_t* p) {
    ++calls;
    lit=std::count(p,p+104,5);
    assert(lit+std::count(p,p+104,0)==104);
  }
} matrix;
CPP
sed -n '/^PowerStatus power;/,/^void setup()/p' ../../apps/SeoulScroll/SeoulScroll.ino | sed '/^void setup()/d' >> "$tmp/display.cpp"
cat >> "$tmp/display.cpp" <<'CPP'
void arm() {
  for (int code : {76,80,81,82}) {
    assert(powerDisplay(code)==code);
    assert(showPower());
    now+=240;
  }
  assert(matrix.lit==34 && pins[LED4_G]==LOW && pins[LED4_R] && pins[LED4_B]);
}
int main() {
  assert(!showPower());
  powerDisplay(71);
  assert(showPower() && matrix.lit==3 && pins[LED4_B]==LOW);
  arm();
  for (int i=0;i<30000;i++) {
    if (i%35==0) assert(powerDisplay(80+(3+i/35)%32)>1);
    assert(showPower() && matrix.calls==2);
  }
  now=power.last+1199;
  assert(showPower() && matrix.calls==2);
  now=power.last+1200;
  assert(showPower() && matrix.calls==3 && pins[LED4_R]==LOW && pins[LED4_G]);
  arm();
  powerDisplay(84);
  assert(showPower() && matrix.calls==6 && power.mode==PowerStatus::ProtocolError);
  powerDisplay(71);
  now+=120000;
  assert(showPower() && matrix.calls==7 && power.mode==PowerStatus::WaitTimeout);
  powerDisplay(0);
  assert(!showPower() && pins[0] && pins[1] && pins[2]);
  powerDisplay(71);
  assert(showPower() && matrix.calls==8);
}
CPP
g++ -I../../apps/SeoulScroll -std=c++11 -Wall -Wextra -Werror "$tmp/display.cpp" -o "$tmp/display"
"$tmp/display"
echo 'Display transitions and 30000 steady polls passed'
