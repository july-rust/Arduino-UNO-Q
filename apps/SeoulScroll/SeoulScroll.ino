#include <Arduino_LED_Matrix.h>
#include <Arduino_RouterBridge.h>
#include "Scroll.h"

Arduino_LED_Matrix matrix;
seoul::Scroll display;
uint32_t pageStart;

void setup() {
  Serial.begin(115200);
  matrix.begin();
  for (auto pin : {LED3_R,LED3_G,LED3_B,LED4_R,LED4_G,LED4_B}) {
    pinMode(pin,OUTPUT);
    digitalWrite(pin,HIGH);
  }
  // Fixed display fixture. No network or local observation in this stage.
  const unsigned year=2026, month=12, day=30;
  char date[20];
  snprintf(date,sizeof date,"%04u-%02u-%02u %s",year,month,day,seoul::weekday(year,month,day));
  display.begin(date,"12:34","-3.5^C","SUNNY");
}

void loop() {
  const uint32_t now=millis();
  if (!display.tick(now)) { yield(); return; }
  auto& current=display.frame();
  matrix.renderBitmap(current.pixels,8,13);
  if (display.position()!=0) return;
  const bool weather=display.weatherPage();
  // Active low. LED3 marks the clock, LED4 represents sunshine.
  digitalWrite(LED3_G,weather?HIGH:LOW);
  digitalWrite(LED4_R,weather?LOW:HIGH);
  digitalWrite(LED4_G,weather?LOW:HIGH);
  char logLine[100];
  snprintf(logLine,sizeof logLine,"ROWS %s steps=%u previous_ms=%u",
           weather?"TEMP/SUNNY":"WED/TIME",display.durationSteps(),unsigned(now-pageStart));
  pageStart=now;
  Serial.println(logLine);
}
