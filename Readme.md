# Assertive System

An Arduino-based proximity sensing and alerting system using Bluetooth communication between a Master and Slave device. The system provides haptic and auditory feedback through buzzers and vibration motors based on ultrasonic distance measurements.

## Overview

This project consists of two Arduino devices (Master and Slave) that communicate via Bluetooth (HC-05) to provide proximity alerts. Each device uses ultrasonic sensors to detect distances and triggers local feedback mechanisms (buzzer and vibration motor) with different patterns based on proximity zones.

## System Components

### Hardware Requirements

**Per Device (Master & Slave):**
- Arduino board (e.g., Arduino Uno, Nano)
- HC-05 Bluetooth module
- HC-SR04 Ultrasonic sensor
- Buzzer (active or passive, supports tone generation)
- Vibration motor (with MOSFET/transistor driver if needed)
- Jumper wires and breadboard

### Pin Configuration

**Master Device:**
- Ultrasonic Sensor: Trigger Pin 9, Echo Pin 10
- Buzzer: Pin 7
- Vibration Motor: Pin 6
- Bluetooth (HC-05): TX on D3, RX on D2

**Slave Device:**
- Ultrasonic Sensor: Trigger Pin 9, Echo Pin 10
- Buzzer: Pin 7
- Vibration Motor: Pin 6
- Bluetooth (HC-05): TX on D3, RX on D2

## Features

### Master Device
- Continuously monitors distance using ultrasonic sensor
- Provides local buzzer and vibration feedback based on proximity
- Sends distance band codes ('0'-'3') to Slave via Bluetooth
- Non-blocking feedback control for smooth operation

### Slave Device
- Receives distance codes from Master via Bluetooth
- Has its own ultrasonic sensor with **priority over Master signals**
- Local sensor overrides Master commands when active
- Manual control via Bluetooth commands (buzzer and vibration)
- Non-blocking feedback patterns

## Distance Bands & Feedback Patterns

The system uses four distance bands, each with unique feedback patterns:

| Band | Distance Range | Code | Feedback Pattern | Interval |
|------|---------------|------|------------------|----------|
| **3** | ≤ 50 cm | '3' | Continuous | 0 ms (always on) |
| **2** | 51-125 cm | '2' | Fast toggle | 250 ms |
| **1** | 126-199 cm | '1' | Slow toggle | 1000 ms |
| **0** | ≥ 200 cm | '0' | Off | N/A |

## Bluetooth Communication

### Master → Slave Codes
- `'0'` - Out of range (turn off)
- `'1'` - Far proximity (slow toggle)
- `'2'` - Medium proximity (fast toggle)
- `'3'` - Close proximity (continuous)

### Manual Slave Control Commands
- `'B'` - Manual buzzer ON
- `'b'` - Manual buzzer OFF
- `'V'` - Manual vibration forced ON
- `'v'` - Manual vibration released/OFF

## Setup Instructions

### 1. Hardware Assembly
1. Connect HC-SR04 ultrasonic sensors to both Arduino boards (Pins 9, 10)
2. Connect buzzers to Pin 7 on both boards
3. Connect vibration motors to Pin 6 (use transistor/MOSFET for proper current handling)
4. Connect HC-05 Bluetooth modules (TX→D3, RX→D2)
5. Power both Arduino boards

### 2. Software Upload
1. Open `Master.ino` in Arduino IDE
2. Select the appropriate board and port
3. Upload to the Master Arduino
4. Open `Slave.ino` in Arduino IDE
5. Upload to the Slave Arduino

### 3. Bluetooth Pairing
1. Power on both devices
2. The HC-05 modules should pair automatically (default baud rate: 38400)
3. If pairing issues occur, configure HC-05 modules manually using AT commands

## Operation

### Normal Operation
1. **Master** continuously measures distance and provides local feedback
2. **Master** sends distance band codes to **Slave** when bands change
3. **Slave** uses its local ultrasonic sensor with priority
4. When **Slave's** local sensor is out of range (Band 0), it applies **Master's** codes

### Priority System (Slave)
- **Highest Priority:** Manual Bluetooth commands (B, b, V, v)
- **Medium Priority:** Local ultrasonic sensor readings
- **Lowest Priority:** Master device codes (applied only when local sensor is idle)

## Serial Monitoring

Both devices output debug information via Serial (9600 baud):
- Distance measurements
- Band changes
- Bluetooth commands received/sent
- Feedback state changes

To monitor:
```
Serial Monitor → 9600 baud
```

## Customization

### Adjustable Parameters

**Buzzer Frequency:**
```cpp
const unsigned int BUZZ_FREQ = 2000; // Hz
```

**Distance Band Thresholds:**
```cpp
if (distance <= 50) return '3';        // Closest
else if (distance <= 125) return '2';  // Medium
else if (distance < 200) return '1';   // Far
else return '0';                       // Out of range
```

**Feedback Intervals:**
```cpp
case '2': masterBeepInterval = 250;  // Fast toggle
case '1': masterBeepInterval = 1000; // Slow toggle
```

**Sensor Sampling Rate:**
```cpp
delay(150); // Master
delay(120); // Slave
```

## Troubleshooting

| Issue | Solution |
|-------|----------|
| No Bluetooth connection | Check HC-05 wiring and baud rate (38400) |
| Erratic distance readings | Ensure ultrasonic sensor has clear line of sight |
| Weak vibration | Use MOSFET/transistor driver for vibration motor |
| Buzzer not working | Verify buzzer type and Pin 7 connection |
| Slave not responding to Master | Check Bluetooth pairing and serial output |

## Technical Details

- **Bluetooth Baud Rate:** 38400
- **Serial Monitor Baud Rate:** 9600
- **Buzzer Control:** Uses `tone()` and `noTone()` functions
- **Vibration Control:** Digital HIGH/LOW
- **Distance Calculation:** Speed of sound = 343 m/s (0.034 cm/μs)
- **Non-blocking Design:** Uses `millis()` for timing instead of `delay()`

## License

This project is open-source and available for educational and personal use.

## Version

**Version 1.0** - January 2026

## Authors

Assertive System Development Team
