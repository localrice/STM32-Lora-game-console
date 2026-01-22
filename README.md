# LoRa Handheld Console (STM32)

A **LoRa-based handheld console** built using **STM32**, **433 MHz LoRa modules**, and a **128×64 OLED display**.  
The system supports multiple interactive modes including **wireless Pong**, **collaborative drawing**, **LoRa test mode**, and **persistent device role configuration**.

Two devices communicate peer-to-peer over LoRa, with roles configurable as **Master** or **Slave**.

---

## Demo Videos

<p align="center">
  <video width="500" controls>
    <source src="videos/pong.mp4" type="video/mp4">
    Your browser does not support the video tag.
  </video>
  <br>
  <em>Two-player Pong over 433 MHz LoRa</em>
</p>

<p align="center">
  <video width="500" controls>
    <source src="videos/drawing.mp4" type="video/mp4">
    Your browser does not support the video tag.
  </video>
  <br>
  <em>Multiplayer drawing mode</em>
</p>


---

## Features

- OLED-based interactive menu system
- Joystick-controlled navigation and input
- Peer-to-peer communication over **433 MHz LoRa**
- Persistent device role storage using EEPROM
- Multiple operating modes:
  - Wireless Pong (2-player)
  - Collaborative drawing canvas
  - LoRa communication test mode
  - Device role settings

---

## Operating Modes

### Pong
- Real-time 2-player Pong over LoRa
- One device acts as **Master** (game logic)
- Other device acts as **Slave** (remote paddle)
- Ball speed increases dynamically over time
- Score synchronized between devices

### Draw with Friend
- Shared pixel canvas (128×64)
- Joystick-controlled cursor
- Toggle brush using SELECT button
- Drawing actions synced wirelessly in real time

### Test Mode
- Raw joystick data exchange over LoRa
- Useful for validating communication and latency
- Displays both local and remote joystick values

### Settings
- Configure device role:
  - **Master**
  - **Slave**
- Role stored in EEPROM and retained after reboot

---

## Hardware Used

- STM32 microcontroller
- 433 MHz LoRa module (SX127x)
- 128×64 OLED display (SSD1306)
- Analog joystick (X/Y axes)
- Push buttons (SELECT, EXIT)

---

## Pin Configuration

### OLED
- I2C via `Wire`

### Joystick & Buttons
| Function      | Pin  |
|---------------|------|
| Joystick X    | PA1  |
| Joystick Y    | PA2  |
| Select Button | PB12 |
| Exit Button   | PB13 |

### LoRa Module
| Signal | Pin |
|-------|-----|
| NSS   | PA4 |
| RST   | PB0 |
| DIO0  | PA0 |

---

## Device Roles

- **Master**
  - Handles game logic and state
  - Sends authoritative data
- **Slave**
  - Receives state updates
  - Sends control inputs back

Role selection is available via **Settings** and saved in EEPROM.

---

## Libraries Used

- Adafruit GFX
- Adafruit SSD1306
- LoRa (SX127x)
- EEPROM
- SPI / Wire

---

## Notes

- Designed for **offline, peer-to-peer** communication
- No WiFi, Bluetooth, or internet required
- Optimized for low bandwidth LoRa links
- Intended for learning, experimentation, and fun

---

## License

Open-source. Free to use, modify, and extend.
