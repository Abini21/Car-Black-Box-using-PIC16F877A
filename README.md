**Project:** Car Black Box using PIC16F877A  
**Programming Language:** Embedded C  
**IDE:** MPLAB X IDE  
**Compiler:** XC8

## Project Description

The Car Black Box is an embedded system developed using the PIC16F877A microcontroller and Embedded C. It is designed to monitor vehicle parameters and record important events with timestamps.
The system provides a menu-driven interface using a Character LCD (CLCD) and matrix keypad. It stores recorded events in external EEPROM and allows users to view, manage, and download the stored logs.

## Features
- Displays real-time clock information.
- Monitors and displays vehicle gear information.
- Records vehicle events with date and time.
- Stores event logs in external EEPROM.
- Provides password-based access.
- Allows users to view recorded logs.
- Supports clearing stored logs.
- Provides log download functionality.
- Allows users to set the time and change the password.

## Hardware Components
- PIC16F877A Microcontroller
- DS1307 Real-Time Clock (RTC)
- AT24C04 External EEPROM
- Character LCD (CLCD)
- Matrix Keypad
- ADC-based Input
- Power Supply

## Software and Technologies Used
- Embedded C
- MPLAB X IDE
- XC8 Compiler
- PIC16F877A
- I2C Communication
- UART (if implemented)
- ADC
- Microcontroller Peripheral Interfacing

## Project Working
1. The system displays the dashboard with real-time clock and vehicle information.
2. Vehicle events are monitored and recorded with timestamps.
3. Recorded events are stored in external EEPROM.
4. Users can access the main menu through password authentication.
5. The menu provides options to view logs, clear logs, download logs, set time, and change the password.
6. The LCD displays the selected information and menu options.

## Menu Options
- View Log
- Clear Log
- Download Log
- Set Time
- Change Password
