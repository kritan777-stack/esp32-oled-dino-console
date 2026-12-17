# ESP32 OLED Dino Console

A standalone handheld arcade game inspired by the Chrome T-Rex runner, built on an ESP32 microcontroller with a 0.96" SSD1306 I2C OLED display and a tactile push button.

![Demo](demo.jpg)

## Features
- **Smooth I2C Framebuffer Graphics:** Runs at ~50 FPS with parallax moving mountains and drifting clouds.
- **Dynamic Gameplay:** Features gravity-based jump physics, randomized cacti, flying bird obstacles after score 5, and Day/Night display inversion every 10 points.
- **Persistent High Score:** Uses the ESP32 `Preferences` (NVS flash) library so the best score stays saved even after unplugging power.

## Hardware & Wiring

| Component | ESP32 Pin | Notes |
| :--- | :--- | :--- |
| **OLED VCC** | `3V3` | 3.3V power |
| **OLED GND** | `GND` | Common ground |
| **OLED SCL** | `GPIO 22` | I2C Clock |
| **OLED SDA** | `GPIO 21` | I2C Data |
| **Jump Button** | `GPIO 4` & `GND` | Uses internal `INPUT_PULLUP` resistor |

## How to Run
1. Install **Arduino IDE 2** with the **ESP32 Board Manager** (`esp32 by Espressif Systems`).
2. Install **Adafruit GFX** and **Adafruit SSD1306** via Library Manager.
3. Open `esp32_dino_game.ino`, select **ESP32 Dev Module**, and click **Upload**.
