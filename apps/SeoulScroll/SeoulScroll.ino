#include <Arduino_LED_Matrix.h>
#include <Arduino_RouterBridge.h>
#include "Scroll.h"

// Zero repeats all four trials. A positive value selects a fixed ms/column.
constexpr unsigned fixedMs=80;
constexpr bool narrowNumbers=true;
constexpr unsigned brightness=5; // 0 off, 1..6 dimmed, 7 original bitmap output
static_assert(brightness<=7,"Invalid brightness");
Arduino_LED_Matrix matrix;
seoul::Scroll display;
uint32_t startMs;
unsigned previousSpeed;

void setup() {
  Serial.begin(115200);
  matrix.begin();
  if (brightness<7) matrix.setGrayscaleBits(3);
  for (auto pin : {LED3_R,LED3_G,LED3_B,LED4_R,LED4_G,LED4_B}) {
    pinMode(pin,OUTPUT);
    digitalWrite(pin,HIGH);
  }
  const unsigned year=2026, month=12, day=30;
  char demo[64];
  snprintf(demo,sizeof demo,"%04u-%02u-%02u %s 12:34 %c -3.5^C",
           year,month,day,seoul::weekday(year,month,day),seoul::Sun);
  display.begin(demo,fixedMs,narrowNumbers);
}

void loop() {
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
  if (display.position()) return;
  const unsigned speed=display.interval();
  if (display.showingLabel() || fixedMs) {
    if (previousSpeed) {
      char line[96];
      snprintf(line,sizeof line,"CENTER ms=%u steps=%u elapsed=%u",
               previousSpeed,display.period(),unsigned(now-startMs));
      Serial.println(line);
    }
    // Active-low speed indicator: green, cyan, blue, magenta.
    digitalWrite(LED3_R,speed==160?LOW:HIGH);
    digitalWrite(LED3_G,speed<=120?LOW:HIGH);
    digitalWrite(LED3_B,speed>=120?LOW:HIGH);
  }
  // Yellow for the sunny demo, off while reading the speed label.
  digitalWrite(LED4_R,display.showingLabel()?HIGH:LOW);
  digitalWrite(LED4_G,display.showingLabel()?HIGH:LOW);
  if (!display.showingLabel()) { startMs=now; previousSpeed=speed; }
}
