🏰 Jump Tower – ESP32 Retro Climbing Game
Created by Waed Iraki for Avi Salmon Engineering Challenge
Jump Tower is a fast-paced vertical climbing game built for ESP32, SSD1306 OLED, push button, and buzzer.

Dodge traps, time your jumps, and climb an infinite tower while the difficulty increases automatically.

This project demonstrates clean modular architecture, animations, sound effects, EEPROM/NVS saving, and real-time rendering on constrained microcontrollers.

🎯 Overview
Jump Tower is a fast-paced platform jumping game where the player climbs a moving tower by timing jumps between shifting platforms.

Difficulty increases dynamically as the tower narrows, platforms move faster, and spacing shrinks.

The game is fully implemented in C++ for the ESP32 and structured into clear, modular components to demonstrate clean engineering design, readability, and extendability.

🛠 Hardware Used

- ESP32 DevKit
- 0.96" OLED Display (SSD1306, I2C)
- Push Button (with internal pull-up)
- Piezo Buzzer
- A few jumper wires

🧩 Game Features

- Dynamic difficulty: platform spacing and width decrease as level increases
- Physics-based jumping using gravity and velocity
- Procedurally generated platforms
- Landing detection with visual flash effects
- Smooth animations with 30 FPS fixed timestep
- Retro sound feedback (jump, landing, game over, victory melody)
- Game win/lose states
- Breaking Platforms (3-Second Survival Rule)

JumpTower/
│
├── JumpTower.ino → Main entry: setup(), loop(), module coordination
├── config.h → All constants, pin definitions, tuning parameters
│
├── input.h/.cpp → Button handling with debouncing & justPressed() logic
├── sound.h/.cpp → Buzzer sound playback helper
│
├── game.h/.cpp → Game state, physics, platform generation, scoring
│ Public getters allow renderer to read game state
│
├── renderer.h/.cpp → All OLED drawing: background, platforms, player,
│ score bar, landing effects, game over/win screens
│
└── README.md → Project documentation (this file)

🎮 How to Play

1. Power the ESP32 with the OLED, button, and buzzer connected.
2. Wait for the intro screen to appear.
3. Press the button to start.
4. Press to jump from platform to platform.
   Reach Level 10 to win.

- Fall off the screen → game over.
- Press again to restart instantly.
