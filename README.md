# Intelligent-Vehicle-Safety-System
# Intelligent Vehicle Engine Lock Using Alcohol, Eye Blink and Heart Rate Monitoring

## Project Overview

The Intelligent Vehicle Engine Lock System is an embedded system-based safety project designed to improve driver safety by monitoring alcohol consumption, driver drowsiness, and heart rate.

The system uses an ESP32 microcontroller to process sensor data and control the vehicle engine through a relay whenever an unsafe condition is detected.

It also provides alerts through a buzzer, LED, LCD display, and an IoT webpage.

## Objectives

- To detect alcohol consumption using an MQ-3 sensor.
- To identify driver drowsiness using an IR eye blink sensor.
- To monitor the driver's heart rate continuously.
- To prevent vehicle operation under unsafe conditions.
- To provide real-time alerts and status monitoring.

## Components Used

| Component           | Purpose               |
| ------------------- | --------------------- |
| ESP32               | Main microcontroller  |
| MQ-3 Sensor         | Alcohol detection     |
| IR Eye Blink Sensor | Drowsiness detection  |
| Pulse Sensor        | Heart rate monitoring |
| Relay Module        | Engine control        |
| Buzzer              | Audio alert           |
| LED                 | Visual indication     |
| LCD Display         | Status display        |

## Working Principle

### 1. Alcohol Detection

The MQ-3 sensor detects alcohol in the driver's breath. If the alcohol level exceeds the predefined threshold, the system locks the engine.

### 2. Drowsiness Detection

The IR eye blink sensor monitors the driver's blinking pattern. If no blink is detected for a predefined time, the system identifies drowsiness and locks the engine.

### 3. Heart Rate Monitoring

The pulse sensor continuously monitors the driver's heart rate in BPM. If the reading goes beyond the predefined safe range, the system locks the engine.

### 4. ESP32 Processing and Control

The ESP32 processes the sensor readings and controls the relay, buzzer, LED, and LCD. The system status is also displayed on an IoT webpage.

When all monitored conditions return to their predefined safe limits, the system allows engine operation and supports automatic recovery.

## Technologies Used

- Embedded C
- ESP32
- Arduino IDE
- Internet of Things (IoT)
- Sensor Interfacing
- Relay Control

## Applications

- Driver safety monitoring systems
- Vehicle safety automation
- Alcohol detection systems
- Driver drowsiness monitoring

## Future Scope

- AI-based driver monitoring using a camera.
- GPS-based vehicle tracking.
- Mobile application integration.
- Additional health monitoring sensors.

## Project Outcome

This project provides a driver safety monitoring solution by integrating alcohol detection, drowsiness detection, and heart rate monitoring using an ESP32 microcontroller.

It helped us gain practical knowledge of embedded systems, sensor interfacing, microcontroller programming, and IoT integration.

