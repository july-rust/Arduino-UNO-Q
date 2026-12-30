#include <Arduino_LED_Matrix.h>
#include <Arduino_RouterBridge.h>
#include "Clock.h"
#include "Weather.h"
#include <atomic>

// The bridge worker writes only while the mailbox is empty.
std::atomic<bool> pending{false};
seoul::Sample sampleTime;
seoul::Clock clockState;

std::atomic<bool> weatherPending{false};
seoul::Observation inbox{}, weather{};

int setWeather(int icon,int tenths,int seconds) {
  const seoul::Observation s{icon,tenths,seconds,millis()};
  if (!s.valid() || weatherPending.load()) return -1;
  inbox=s;
  weatherPending.store(true);
  return 1;
}

int setKst(int date,int ms) {
  const seoul::Sample s{date,ms,millis()};
  if (!s.valid() || pending.load()) return -1;
  sampleTime=s;
  pending.store(true);
  return int(s.tick & 0x7fffffff);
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
  while (!Bridge.provide("seoul_sync",setKst)) delay(5000);
  while (!Bridge.provide("seoul_weather",setWeather)) delay(5000);
}

void loop() {
  if (weatherPending.load()) {
    weather=inbox;
    weatherPending.store(false);
  }
  if (pending.load()) {
    clockState.receive(sampleTime);
    pending.store(false);
  }
  const uint32_t now=millis();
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
    weather.append(now,line);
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
    if (!fixedMs) {
      // Active-low speed indicator: green, cyan, blue, magenta.
      digitalWrite(LED3_R,speed==160?LOW:HIGH);
      digitalWrite(LED3_G,speed<=120?LOW:HIGH);
      digitalWrite(LED3_B,speed>=120?LOW:HIGH);
    }
  }
  if (!display.showingLabel()) { startMs=now; previousSpeed=speed; previousSteps=display.period(); }
}

