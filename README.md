# STM32 Door Access System

A door lock that opens only when you scan a registered RFID card and then type the right PIN. When nobody is around, the board goes to sleep to save power and wakes up when someone walks up to it.

We built this as a team of 5 for the Embedded System Design course at BITS Pilani, using the STM32F407 Discovery board.

![Hardware](Images/Hardware.png)

## Features

- RFID card (PN532 over SPI) plus a 4 digit PIN on a 4x4 keypad
- Users are saved in the STM32's flash memory, so they stay after a power cut
- Three wrong PINs lock the system for 30 seconds
- A master card opens an admin menu to add or remove users
- Power saving: the board sleeps in STOP mode with only the PIR sensor on. When it detects motion, it wakes up and turns on the ultrasonic sensor. Only when someone is within 30 cm does it turn on the screen, keypad and RFID reader. After each use everything is switched off again.
- An LDR turns on the entrance light when it is dark

![Architecture](Images/Architecture.png)

## Files

- `Code/main.c` runs the main logic and power saving
- `Code/rfid.c` talks to the RFID reader
- `Code/database.c` stores users in flash
- `Code/sensors.c` handles the PIR, ultrasonic sensor and LDR
- `Code/ui.c` handles the OLED screen and keypad

Written in C using the STM32 HAL along with some direct register access. (Nov to Dec 2026)
