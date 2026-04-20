# Industrial Automated Sorting System

An Arduino-based smart conveyor belt system designed for automated height-based item classification. This project integrates real-time environmental monitoring, fail-safe safety protocols, and precise chronological data logging for industrial traceability.

## 🚀 Overview

This system serves as a prototype to automate the sorting of packages into two categories: **Ascensor**/Elevator (High) and **Escalera**/Escalator (Low). Beyond simple sorting, the firmware implements a robust safety layer that monitors ambient conditions to protect sensitive electronic components and ensure operator safety.

You can test the system directly in your browser without any hardware setup:
**[Run on Wokwi Simulation](https://wokwi.com/projects/461663016529517569)**

## 📸 Preview
![Simulation Preview](./simulation_preview.png)

## 🛠️ Hardware Architecture

The system is built on the **Arduino Uno** platform, utilizing the **I2C bus** to minimize wiring and maximize scalability.

* **Controller:** Arduino Uno (ATmega328P).
* **Sensors:**
    * **HC-SR04:** Ultrasonic sensor for high-precision distance measurement (compensated by temperature).
    * **DHT22:** High-accuracy Temperature & Humidity sensor.
    * **DS1307 RTC:** Real-Time Clock for millisecond-precise timestamping.
* **Actuators & HMI:**
    * **Servo:** Diverter gate for package classification.
    * **LCD 1602 (I2C):** Visual interface for real-time production metrics.
    * **Buzzer & LED Array:** Visual and acoustic feedback for system status and emergencies.

## 🧠 Key Features

### 1. Advanced Sensing & Filtering
* **Dynamic Sound Velocity:** The system recalculates the speed of sound based on DHT22 temperature readings to maintain ultrasonic accuracy across varying climates.
* **Signal Debouncing:** Implements a logic filter to discard "sonic bounces" and incoherent readings, preventing false production counts.

### 2. Industrial Data Logging (CSV)
Outputs a continuous stream of data via Serial in **CSV format** for easy integration with Excel or database systems.
* **Format:** `HH:MM:SS, Count, Height_cm, Category, Temp_C, Hum_%`

### 3. Fail-Safe Security Protocol
Monitors environmental thresholds (**Temp > 45°C** or **Humidity out of 20-75% range**). 
* **Emergency Stop:** If a threshold is breached, the system enters a hardware-locked infinite loop, moves the actuator to a neutral safety position, and triggers a synchronized alarm.
* **Manual Reset:** Requires a physical technician inspection and hardware reset to resume operations.

## 💻 Software Implementation

* **`medirDistancia()`**: Handles pulse triggering and echo timing. It corrects the speed of sound based on current ambient temperature.
* **`controlSeguridad()`**: Validates data integrity (NaN checks) and monitors environmental thresholds.
* **`paradaEmergencia()`**: Manages critical states, logs the event with a timestamp, and locks the system for safety.
* **`actualizarPantalla(total, via, temp, hum)`**: Manages the Local HMI. It clears the LCD and formats the layout to show the total piece count, the detected class (using substrings for optimized display), and the current environmental conditions (T/H) with one decimal precision.

## 🔧 Simulation

This project is fully compatible with **Wokwi**. To run the simulation:
1.  Open the `diagram.json` in a Wokwi-compatible environment.
2.  Ensure `libraries.txt` includes `DHT sensor library`, `LiquidCrystal I2C`, `Servo` and `RTClib`.
3.  Upload `industrial_sorter.ino`.

## 📄 Author
This project was developed for academic and prototyping purposes by Javier Serrano Jodral.
