# ESP32 Rover Control Station

A local Wi-Fi controlled educational robotics prototype combining embedded firmware, a responsive browser dashboard, a microwave motion sensor, and a phone-camera computer vision stream.

![Dashboard layout preview with simulated telemetry](docs/dashboard-preview.svg)

*Offline illustration of the implemented dashboard layout. No hardware or camera connected.*

![System architecture](docs/architecture.svg)

## What it does

- ESP32-hosted control interface with joystick and keyboard input.
- Differential steering through a dual-channel L298N motor driver.
- RCWL-0516 motion status displayed in a radar-style panel (binary motion only, not distance or direction).
- Mobile IP-camera stream displayed in the dashboard; optional laptop-side OpenCV processing and Flask MJPEG streaming.
- Browser-side drive lock and firmware command timeout; neither replaces a physical cutoff.

## Repository layout

| Path | Purpose |
| --- | --- |
| `firmware/esppj/esppj.ino` | ESP32 control firmware |
| `firmware/esppj/Dashboard.h` | Embedded HTML, CSS and JavaScript |
| `firmware/esppj/Config.example.h` | Local Wi-Fi password template |
| `vision/rover.py` | Optional camera processing server |
| `vision/requirements.txt` | Python dependencies |
| `docs/architecture.svg` | Illustrative system diagram |
| `docs/dashboard-preview.svg` | Offline dashboard layout illustration |

## Running the prototype

1. Install the ESP32 board package in Arduino IDE. Copy `firmware/esppj/Config.example.h` to `Config.h` in the same folder and choose your own unique Wi-Fi password. Open `esppj.ino`.
2. The dashboard is served on the local ESP32 AP at `http://192.168.4.1`. Connect the phone and laptop to the same local network.
3. With a compatible phone IP camera app, start its local MJPEG stream. Enter its URL into the dashboard. The example address is `http://192.168.4.2:8080/video`; use the address displayed by your camera app.
4. For the optional computer vision preview, use a Python environment with OpenCV 4.x. Edit the camera URL if necessary.

```sh
cd vision
python -m pip install -r requirements.txt
python rover.py
```

Open `http://127.0.0.1:5000` on the laptop or enter `http://127.0.0.1:5000/video` in its dashboard. The local vision server is intentionally bound to loopback. The original HOG detector is a people-detection example, not a general object classifier; it is separate from motor control.

## Project status

This repository preserves the latest firmware and dashboard recovered from the project conversation, with private Wi-Fi credentials removed and local configuration separated. The Python example uses the reported local camera URL and an OpenCV 4.x dependency constraint. It is not a claim that the exact laptop working copy or assembled hardware has been verified.

- Python syntax check: passed.
- Dashboard JavaScript syntax check: passed.
- Mock UI checks: locked startup, keyboard command/release, window blur and simulated connection-loss states. No hardware connected.
- Full ESP32 hardware compilation, camera connection, and integrated physical demonstration: not independently verified.
- The power distribution PCB and chassis are separate hardware integration work. Do not rely on this repository as certification of a power board or motor-current rating.

Operate only on a trusted private network and with appropriate physical supervision. The browser lock is not a persistent firmware interlock. The firmware command timeout is not a measured stopping time and does not replace a physical power cutoff. Real project photos and a hardware demo can be added later.

