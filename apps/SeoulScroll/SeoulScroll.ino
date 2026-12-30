#include <Arduino_LED_Matrix.h>
#include <Arduino_RouterBridge.h>
#include "Scroll.h"

constexpr uint32_t SCROLL_INTERVAL_MS = 80;
constexpr char demo[] = "2026-12-30 12:34 SUNNY -3.5^C";
Arduino_LED_Matrix matrix;
seoul::Scroll scroll;
uint32_t interval = SCROLL_INTERVAL_MS;
uint32_t started, previous, shortest = UINT32_MAX, longest;
unsigned cycles;

void setup() {
  Serial.begin(115200);
  matrix.begin();
  scroll.queue(demo);
}

void loop() {
  uint32_t now = millis();
  if (!scroll.tick(now, interval)) {
    yield();
    return;
  }
  auto& current = scroll.frame();
  matrix.renderBitmap(current.pixels, 8, 13);
  if (cycles) {
    uint32_t dt = now - previous;
    if (dt < shortest) shortest = dt;
    if (dt > longest) longest = dt;
  }
  previous = now;
  if (scroll.position() != 0) return;
  if (cycles) {
    char line[100];
    snprintf(line, sizeof(line), "SCROLL cycle=%u ms=%u steps=%u total=%u min=%u max=%u",
             cycles, unsigned(interval), scroll.period(), unsigned(now-started),
             unsigned(shortest), unsigned(longest));
    Serial.println(line);
  }
  started = now;
  shortest = UINT32_MAX;
  longest = 0;
#ifdef SCROLL_COMPARE
  constexpr uint32_t speeds[] = {60,40,50,60,70,80};
  interval = cycles < 6 ? speeds[cycles] : SCROLL_INTERVAL_MS;
#endif
  ++cycles;
}
