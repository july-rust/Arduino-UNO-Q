#include <Arduino_LED_Matrix.h>
#include <Arduino_RouterBridge.h>
#include "Clock.h"
#include <atomic>

std::atomic<int> inbox{0};
seoul::Clock clockState;

bool setKst(int value) {
  if (!seoul::validTime(value)) return false;
  inbox.store(value);
  return true;
}

// Zero repeats all four trials. A positive value selects a fixed ms/column.
constexpr unsigned fixedMs=80;
constexpr bool narrowNumbers=true;
constexpr unsigned brightness=5; // 0 off, 1..6 dimmed, 7 original bitmap output
static_assert(brightness<=7,"Invalid brightness");
Arduino_LED_Matrix matrix;
seoul::Scroll display;
uint32_t startMs;
unsigned previousSpeed, previousSteps;

void setup() {
  Bridge.begin();
  Serial.begin(115200);
  matrix.begin();
  if (brightness<7) matrix.setGrayscaleBits(3);
  for (auto pin : {LED3_R,LED3_G,LED3_B,LED4_R,LED4_G,LED4_B}) {
    pinMode(pin,OUTPUT);
    digitalWrite(pin,HIGH);
  }
  display.begin("SYNC",fixedMs,narrowNumbers);
  if (!Bridge.provide("seoul_time",setKst)) Serial.println("TIME bind failed");
}

void loop() {
  const uint32_t now=millis();
  const int value=inbox.exchange(0);
  if (value) clockState.receive(value,now);
  if (!display.tick(now)) { yield(); return; }
  auto& current=display.frame();
  if (brightness==7) {
    matrix.renderBitmap(current.pixels,8,13);
  } else {
    static uint8_t gray[104];
    for (unsigned y=0;y<8;++y)
      for (unsigned x=0;x<13;++x)
        gray[13*y+x]=current.pixels[y][x]*brightness;
    matrix.draw(gray);
  }
  // The last frame is blank. Replace the strip before its first lit pixel.
  if (!display.showingLabel() && display.position()+1==display.period()) {
    char line[32];
    clockState.format(now,line);
    display.replace(line,narrowNumbers);
    Serial.println(line);
  }
  if (display.position()) return;
  const unsigned speed=display.interval();
  if (display.showingLabel() || fixedMs) {
    if (previousSpeed) {
      char line[96];
      snprintf(line,sizeof line,"CENTER ms=%u steps=%u elapsed=%u",
               previousSpeed,previousSteps,unsigned(now-startMs));
      Serial.println(line);
    }
    // Active-low speed indicator: green, cyan, blue, magenta.
    digitalWrite(LED3_R,speed==160?LOW:HIGH);
    digitalWrite(LED3_G,speed<=120?LOW:HIGH);
    digitalWrite(LED3_B,speed>=120?LOW:HIGH);
  }
  if (!display.showingLabel()) { startMs=now; previousSpeed=speed; previousSteps=display.period(); }
}
