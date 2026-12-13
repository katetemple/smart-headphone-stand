# Smart Headphone Stand Setup

## Overview

The smart headphone stand helps users wearing noise-cancelling headphones to stay aware of important surround sounds. When the headphones are removed from the stand, the system uses the onboard microphone and a machine learning model to detect door knocking and phone ringing. An RGB LED matrix displays an animation corresponding to the detected sound.

The Blynk dashboard allows the user to enable or disable sound detection, view the listening status and see the last sound that triggered an alert. The main functionality can operate locally without Wi-Fi.

## Hardware Required

- XIAO ESP32S3 Sense microcontroller
- XIAO expansion board
- Magnetic Hall effect sensor
- Magnet attached to the headphones
- Grove 8 × 8 RGB LED Matrix
- Grove cable and jumper wires
- USB-C cable
- Headphone stand

### Hardware Connections

| XIAO ESP32S3 pin | Component                   | Connection |
| ---------------- | --------------------------- | ---------- |
| D2 (GPIO3)       | Magnetic Hall effect sensor | Signal     |
| 3.3V             | Magnetic Hall effect sensor | VCC        |
| GND              | Magnetic Hall effect sensor | GND        |
| D4 (GPIO5)       | RGB LED matrix              | SDA        |
| D5 (GPIO6)       | RGB LED matrix              | SCL        |
| 3.3V             | RGB LED matrix              | VCC        |
| GND              | RGB LED matrix              | GND        |

Connect the LED matrix to an IIC port on the expansion board using a Grove cable.

## Arduino IDE Setup

Open `main/main.ino` in Arduino IDE.

### Libraries to install:

- Blynk by Blynk
- BlynkNcpDriver by Volodymyr Shymanskyy
- Download the [Seeed RGB LED Matrix library](https://github.com/Seeed-Studio/Seeed_RGB_LED_Matrix) and include it in Arduino IDE.

Install the ESP32 package by Espressif Systems in boards managers.
Add the following URL to Additional Boards Manager URLs in Files -> Preferences:

`https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`

## Edge Impulse Model

The sound classification model was trained using my own audio dataset in Edge Impulse. It recognises three sound categories: `background`, `knock` and `ringtone`.

Edge Impulse project: (https://studio.edgeimpulse.com/public/1177717/live)

Install the trained model by going to the Deployment section, select **Arduino library** as the deployment target, **EON Compiler** as the Inference engine and **Quantized (int8)** for Model optimizations and performance. Include the downloaded zip as a library in Arduino IDE.

## How to set up the Blynk template

1. Open the Templates section and create a new template..
2. Select ESP32 as the hardware and Wi-Fi as the connection type.
3. Open the template's Datastreams section and create the following datastreams.

| Virtual pin | Name                | Data type | Settings / purpose                          |
| ----------- | ------------------- | --------- | ------------------------------------------- |
| V0          | Sound Detection     | Integer   | Min 0, max 1, default 1.                    |
| V1          | Listening Status    | String    | Displays "Listening..." or "Not listening"  |
| V2          | Last Detected Sound | String    | Displays "Door knocking" or "Phone ringing" |

### Dashboard

Add a Switch widget connected to V0 and two value display widgets connected to V1 and V2. Label them Sound Detection, Listening Status and Last Detected Sound.

Create a new device from the template in Blynk Console. Get its authentication token in the device information and copy the template ID and template name from the template information.

## Wi-Fi and Blynk Credentials

1. Make a copy of secrets.example.h and name it `secrets.h`.
2. Insert Wi-Fi and Blynk details.

## How to upload the Firmware

1. Connect the XIAO ESP32S3 Sense to a computer using a USB-C cable.
2. Open `main.ino` in Arduino IDE.
3. Under **Tools**, select the XIAO_ESP32S3 board and the correct serial port.
4. Click Upload to transfer the firmware to the board.
5. Open the Serial Monitor to check that the microphone and LED matrix initialise successfully.

## How to Use the System

1. Power the XIAO ESP32S3 Sense using USB-C.
2. Place the headphones on the stand so the magnet is detected by the Magnetic Hall effect sensor.
3. Ensure sound detection is enabled on the Blynk dashboard, if connected.
4. Remove the headphones from the stand to activate sound detection.
5. Knock on a door or play a phone ringtone (the iPhone classic Old Phone ringtone).
6. The corresponding LED animation is displayed for approximately five seconds when either sound is detected.
7. If Blynk is connected, the dashboard displays the listening status and the last sound that triggered an alert.
8. Return the headphones to the stand or disable sound detection using the Blynk switch to stop sound detection.

Wi-Fi is only needed for the remote dashboard. The system works locally offline aswell.

## Demonstration Video

[DEMONSTRATION VIDEO](https://iadt-my.sharepoint.com/:v:/r/personal/n00232220_iadt_ie/_layouts/15/stream.aspx?id=%2Fpersonal%2Fn00232220_iadt_ie%2FDocuments%2FCA3_demo.mov&nav=eyJyZWZlcnJhbEluZm8iOnsicmVmZXJyYWxBcHAiOiJTdHJlYW1XZWJBcHAiLCJyZWZlcnJhbFZpZXciOiJTaGFyZURpYWxvZy1MaW5rIiwicmVmZXJyYWxBcHBQbGF0Zm9ybSI6IldlYiIsInJlZmVycmFsTW9kZSI6InZpZXcifX0%3D&share=cQpXj7btAOdsS5RAIm-ONy7NEgUDQD5vyObffNM6a33EmpYDcQ)
