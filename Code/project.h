#ifndef PROJECT_H
#define PROJECT_H

#include "stm32f4xx.h"
#include <stdint.h>

void     sensors_init(void);
uint8_t  presence_detected(void);
uint16_t distance_cm(void);
uint8_t  is_dark(void);
void     lock_led(uint8_t on);
void     light_led(uint8_t on);
void     alarm_led(uint8_t on);
void     ultrasonic_power(uint8_t on);
void     ldr_power(uint8_t on);

void     rfid_init(void);
uint8_t  rfid_read_uid(uint8_t *uid);
void     rfid_power(uint8_t on);

void     ui_init(void);
char     keypad_get_key(void);
void     oled_show(const char *line1, const char *line2);
void     ui_power(uint8_t on);

uint32_t millis(void);
void     delay_ms(uint32_t ms);

#endif
