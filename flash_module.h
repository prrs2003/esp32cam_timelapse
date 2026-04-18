#ifndef FLASH_MODULE_H
#define FLASH_MODULE_H

void flash_init();
void flash_force_on();
void flash_off();
void flash_blink(int times, int delay_ms);

#endif