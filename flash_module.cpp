#include <Arduino.h>
#include "config.h"
#include "flash_module.h"

void flash_init() {
  pinMode(flash_pin, OUTPUT);
  digitalWrite(flash_pin, LOW);
}

void flash_force_on() {
  pinMode(flash_pin, OUTPUT); 
  digitalWrite(flash_pin, HIGH);
}

void flash_off() {
  digitalWrite(flash_pin, LOW);
}

void flash_blink(int times, int delay_ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(flash_pin, HIGH);
    delay(delay_ms);
    digitalWrite(flash_pin, LOW);
    if (i < times - 1) delay(delay_ms);
  }
}