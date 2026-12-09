IoT-Based Smart Door Security and Access Control System Using ESP32

Project Overview

This project is an IoT-based smart door security and access control system developed using the ESP32 microcontroller. It combines RFID authentication, PIR motion detection, automatic door locking and unlocking, and email notifications to improve security.

Key Features

- RFID-based access authentication.
- Motion detection using a PIR sensor.
- Automatic door locking and unlocking using a servo motor.
- Buzzer alert for unauthorized access.
- Red and green LED indications.
- Email notifications through Wi-Fi using Gmail SMTP.
- Five-second RFID scanning period after motion detection.

Hardware Components

- ESP32 development board
- MFRC522 RFID reader and RFID cards
- PIR motion sensor
- Servo motor
- Buzzer
- Red LED and green LED
- Resistors, breadboard and jumper wires

Software and Technologies

- Arduino IDE
- Embedded C/C++
- ESP32
- RFID
- IoT
- Wi-Fi
- Gmail SMTP

Working Principle

1. The PIR sensor detects movement near the door.
2. The system waits five seconds for an RFID card.
3. The ESP32 checks the card information.
4. An authorized card unlocks the door using the servo motor.
5. Scanning the same authorized card again locks the door.
6. An unauthorized card or failure to scan within five seconds activates the buzzer and red LED and triggers an email alert.

Applications

- Smart homes
- Offices
- College laboratories
- Server rooms
- Restricted-access areas

Learning Outcomes

- ESP32 programming
- Sensor interfacing
- RFID authentication
- Servo motor control
- Wi-Fi communication
- IoT email notifications
- Teamwork and project coordination

Future Scope

- Mobile application integration
- Access history and logging
- Multiple user authentication
- Backup power supply
- Improved physical locking mechanism

Conclusion

This project demonstrates the integration of embedded systems, RFID technology, motion detection, and IoT communication to develop a smart door security and access control prototype.
