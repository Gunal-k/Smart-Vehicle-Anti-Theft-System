# 🚨 Smart Bike Anti-Theft & Vehicle Security System

<p align="center">
  <strong>An Arduino-based vehicle security prototype with GSM communication, GPS tracking, ignition monitoring, and remote SMS control.</strong>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-Arduino_UNO-00979D?style=for-the-badge&logo=arduino&logoColor=white" alt="Arduino UNO">
  <img src="https://img.shields.io/badge/Language-C%2B%2B-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++">
  <img src="https://img.shields.io/badge/Communication-GSM-orange?style=for-the-badge" alt="GSM">
  <img src="https://img.shields.io/badge/Tracking-GPS-green?style=for-the-badge" alt="GPS">
</p>

---

## 📸 Project Preview

<p align="center">
  <!-- Add your prototype image here -->
  <img src="project.png" alt="Smart Bike Anti-Theft System Prototype" width="700">
</p>

<!-- <p align="center">
  <em>Hardware prototype — replace this image with your actual project photograph.</em>
</p> -->

## 📖 Overview

The **Smart Bike Anti-Theft System** is an embedded security prototype designed to improve vehicle protection through remote monitoring and SMS-based control.

Built around the **Arduino UNO**, the system integrates a SIM900A GSM module, NEO-6M GPS module, ignition monitoring circuit, relay, and buzzer.

When security mode is armed, the system monitors the ignition signal. If unauthorized ignition activity is detected, it activates an alarm, cuts the test motor circuit through a relay, and sends an SMS alert to the registered owner.

The project explores how embedded systems, wireless communication, and GPS technology can work together to create an affordable vehicle-security solution.

## ✨ Key Features

| Feature                    | Description                                                   |
| -------------------------- | ------------------------------------------------------------- |
| 🔐 Remote Security Control | Arm and disarm the system through SMS                         |
| 🚨 Theft Detection         | Detect ignition activation while armed                        |
| 📩 SMS Alerts              | Notify the owner when theft activity is detected              |
| 📍 GPS Tracking            | Retrieve coordinates and generate a Google Maps location link |
| 🔊 Audible Alarm           | Activate a buzzer during an alarm event                       |
| ⚡ Motor Cutoff             | Control a low-voltage test motor using a relay                |
| 💾 State Persistence       | Store security state using Arduino EEPROM                     |
| 📟 LCD Monitoring          | Display system mode and security status                       |
| 🔑 Sender Authentication   | Check incoming SMS sender against the configured owner number |

## 🧠 System Architecture

```mermaid
flowchart TD
    A[Ignition Signal] --> B[Arduino UNO]
    B <--> C[SIM900A GSM Module]
    B <--> D[NEO-6M GPS Module]
    B --> E[16x2 LCD Display]
    B --> F[Buzzer]
    B --> G[Relay Module]
    G --> H[DC Motor Test Load]
    C <--> I[Owner Mobile Phone]
    D --> J[GPS Coordinates]
    J --> C
```

## ⚙️ Hardware Components

| Component             | Purpose                |
| --------------------- | ---------------------- |
| Arduino UNO R3        | Main controller        |
| SIM900A GSM Module    | SMS communication      |
| NEO-6M GPS Module     | GPS location data      |
| 16×2 LCD              | System status display  |
| 1-Channel Relay       | Motor cutoff control   |
| Buzzer                | Audible alarm          |
| Ignition Sensor       | Detect ignition state  |
| LM2596 Buck Converter | Regulated power supply |
| DC Motor              | Low-voltage test load  |

## 🔌 Pin Configuration

| Module               | Arduino UNO Pin |
| -------------------- | --------------- |
| LCD RS               | D12             |
| LCD EN               | D11             |
| LCD D4               | D5              |
| LCD D5               | D4              |
| LCD D6               | D3              |
| LCD D7               | D2              |
| SIM900A RX (Arduino) | D7              |
| SIM900A TX (Arduino) | D8              |
| GPS TX (Arduino RX)  | D6              |
| GPS RX (Arduino TX)  | D9              |
| Relay IN             | D10             |
| Buzzer               | D13             |
| Ignition Signal      | A0              |

**Serial configuration**

- SIM900A: 19200 baud
- NEO-6M: 9600 baud
- USB Serial Monitor: 9600 baud

## 📱 SMS Command Reference

Send these commands from the authorized mobile number.

| Command     | Action                             |
| ----------- | ---------------------------------- |
| `ARM`       | Activate security monitoring       |
| `DISARM`    | Deactivate security monitoring     |
| `STATUS`    | Request current system status      |
| `LOCATE`    | Request GPS location               |
| `ALARM`     | Trigger remote alarm               |
| `MOTOR OFF` | Cut motor power                    |
| `MOTOR ON`  | Restore motor power when permitted |
| `TEST`      | Test SMS response                  |
| `HELP`      | Display supported commands         |

## 🔄 How It Works

1. **Initialization:** The Arduino initializes the GSM module, GPS module, LCD, relay, and buzzer.
2. **Security activation:** The owner sends `ARM` by SMS. The system checks that the ignition is OFF before arming.
3. **Ignition monitoring:** The Arduino continuously checks the ignition signal.
4. **Theft detection:** If ignition becomes active while armed, the system triggers the alarm.
5. **Response:** The buzzer activates, the relay cuts the test motor circuit, and an SMS alert is sent.
6. **Location reporting:** When a fresh GPS fix is available, the system can include a Google Maps link in its SMS response.
7. **Recovery:** The owner can send `DISARM` to clear the alarm and restore normal test operation.

## 🛠️ Software & Technologies

- **Embedded C++** — Firmware development
- **Arduino IDE** — Compilation and uploading
- **EEPROM** — Persistent state storage
- **SoftwareSerial** — GSM and GPS serial communication
- **AT Commands** — SIM900A modem control
- **NMEA GPS Data** — Coordinate parsing

## 🚀 Getting Started

### 1. Clone the repository

```bash
git clone https://github.com/Gunal-k/Smart-Vehicle-Anti-Theft-System
```

### 2. Open the firmware

Open:

```text
firmware/vehicle_security_system/vehicle_security_system.ino
```

### 3. Configure the owner number

In the firmware, replace the placeholder with your authorized number:

```cpp
const char OWNER_PHONE[] = "+91XXXXXXXXXX";
```

Do not commit your personal phone number or other private credentials to a public repository.

### 4. Configure the hardware

Connect the modules according to the pin configuration and verify the power supply and common ground.

### 5. Upload the firmware

- Open the sketch in Arduino IDE.
- Select **Arduino UNO**.
- Select the correct COM port.
- Compile and upload the sketch.
- Open Serial Monitor at 9600 baud.

## ⚠️ Safety & Testing Notes

- This is an educational prototype, not a certified vehicle-security product.
- Test the relay using a low-voltage DC motor, not a real motorcycle ignition or engine circuit.
- Never connect a 12V vehicle signal directly to an Arduino input.
- Use appropriate voltage regulation and protection for the GSM module.
- Ensure a common ground where required.
- GPS location reporting requires an adequate satellite fix and suitable outdoor conditions.
- Test alarm recovery and relay behaviour before any real-world deployment.

## 🗺️ Project Roadmap

- [x] Arduino-based controller
- [x] SIM900A GSM communication testing
- [x] SMS command handling implementation
- [x] Ignition monitoring implementation
- [x] Relay and buzzer control implementation
- [x] EEPROM state persistence implementation
- [x] Complete integrated GSM SMS testing
- [x] Validate incoming SMS authentication
- [x] Complete GPS outdoor testing
- [x] Improve non-blocking GSM/GPS communication
- [x] Build a compact hardware enclosure
- [x] Perform extended reliability testing

## 🎯 Learning Outcomes

This project provides practical experience with:

- Microcontroller programming and embedded systems
- GSM communication using AT commands
- GPS data parsing and coordinate conversion
- Hardware interfacing and relay control
- EEPROM-based state management
- Serial communication and hardware debugging
- Integrating multiple electronic modules into one system

## 🤝 Contributing

Suggestions, improvements, and contributions are welcome.

1. Fork the repository.
2. Create a feature branch.
3. Commit your changes.
4. Open a pull request.

## 👨‍💻 Author

<p align="center"><strong>Gunal K</strong></p>

<p align="center">Aspiring Software Developer | Embedded Systems Enthusiast</p>

<p align="center">
&#x20; <strong>Built to explore the intersection of electronics, embedded systems, and intelligent vehicle security.</strong>
</p>

---

<p align="center">
&#x20; ⭐ If you find this project interesting, consider giving the repository a star!
</p>
