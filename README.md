# Catching Stick Game (ESP32 + Arduino Uno with LinkC12)

This project is a two-board interactive game where an **ESP32** and an **Arduino Uno** communicate using **LinkC12**.  
The game involves catching a stick (or object) through input using a **play switch + servo** and displaying the **pre-start time on a 7-segment display**.  

## Features
- ESP32 handles wireless connection and main game logic
- Arduino Uno handles input (play switch), servo control, and 7-segment display
- Communication between boards via **LinkC12**
- Cross-platform project using PlatformIO

## Requirements
- ESP32 Devkit V1
- Arduino Uno
- LinkC12 interface
- PlatformIO (VS Code)

## Project Structure
catching-stick-game-ESP32-UNO/
├── esp32/ # ESP32 source files
│ └── main.cpp
├── uno/ # Arduino Uno source files
│ └── main.cpp
├── lib/ # Custom libraries (if any)
├── include/ # Header files
├── platformio.ini
└── README.md

## How to Run
1. Clone this repository:
   ```bash
   git clone https://github.com/abdulrehmanem/catching-stick-game-ESP32-UNO.git
Open the project in VS Code with PlatformIO.

For ESP32:
Open the esp32/ folder in PlatformIO

Build and upload main.cpp to the ESP32 board

For Arduino Uno:
Open the uno/ folder in PlatformIO

Build and upload main.cpp to the Uno board

➡️ Finally, connect the ESP32 and Arduino Uno together via LinkC12, wiring each to its respective hardware components.

