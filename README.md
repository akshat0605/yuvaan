# Yuvaan — Extraterrestrial Rover | Electrical Systems

> **Robotic Club, IIT Guwahati**  
> My contribution to the Yuvaan rover covers the complete **electrical and electronics architecture** : power systems, communication, PCB design, and low-level motor/servo control firmware.

---

## The Rover

<p align="center">
  <img src="images/yuvaan.jpeg" width="500" alt="Yuvaan rover at IRC 2026"/>
  <br>
  <em>Yuvaan at International Rover Challenge 2026, Udupi — Rank 18 out of 100+ teams</em>
</p>

<p align="center">
  <img src="images/yuvaan_labelled.png" width="600" alt="Yuvaan rover labelled components"/>
  <br>
  <em>Key mechanical and electronic subsystems of the rover</em>
</p>

---

## My Contributions — Electrical & Electronics

### 1. Power Management System
<p align="center">
  <img src="images/electronics_labelled.png" width="650" alt="Electronics bay with labelled components"/>
  <br>
  <em>Electronics bay — DC-AC converter, main PCB, Cytron MDD20A motor drivers, NVIDIA Jetson Orin Nano, battery packs</em>
</p>

Designed and built a **multi-rail power distribution system** for the entire rover delivering:

| Rail | Voltage | Load |
|---|---|---|
| AC Rail | 230V AC | High-power peripherals via DC-AC inverter |
| Motor Driver Rail | 24V DC | Cytron MDD20A motor drivers |
| Main Logic Rail | 12V DC | General electronics |
| Microcontroller Rail | 5V DC | Arduino, sensors |
| Low-power Rail | 3.3V DC | ESP32, logic ICs |

- Designed isolated supply lines for motor drivers to prevent noise coupling into control electronics
- Integrated battery pack management with appropriate fusing and protection

---

### 2. Backup Communication System

- Designed a **redundant backup communication link** using **ESP32** paired with a **2.4 GHz 10-channel transceiver**
- Ensures fail-safe rover control continuity when primary communication link is interrupted
- Integrated onto the main PCB alongside primary control units

---

### 3. Custom Main PCB

- Designed a **custom PCB** consolidating all rover electronics — ESP32, control units, power regulation, and signal routing — into a single board
- **Fully modular architecture** enabling rapid component-level replacement in the field
- Significantly reduced wiring complexity compared to point-to-point wiring

---

### 4. Motor & Servo Control Firmware (Arduino)

Developed Arduino-based firmware for low-level hardware control, interfaced with ROS over rosserial:

#### Drive Control (`Drive_final/`)
- **Differential drive** using Cytron MDD20A motor drivers
- Joystick-mapped throttle (RT/LT triggers) and steering (left analog stick)
- 4 speed modes: Slow (25%) / Medium (50%) / Fast (75%) / Max (100%)
- **360° continuous rotation servo** control via microsecond PWM (`writeMicroseconds()`)
- Range: 1000–2000μs with 1500μs = stopped; incremental D-pad step control
- **500ms safety timeout** — auto-stops all actuators on communication loss

#### Dual Servo Control (`dual_servo_controller/`)
- Independent control of **2 × 360° servos** via right analog stick axes
- Hold-to-move with 0.1 deadzone to prevent stick drift
- Both servos operate simultaneously without interference

#### Unified Controller (`unified_controller/`)
- Single Arduino sketch controlling **2 drive motors + 3 servos** simultaneously
- D-pad servo (hold-to-move) + right stick servos (proportional speed)
- Custom ROS message: `unified_control.msg` with 6 fields

#### Autonomous Behaviour (`autonomus.py`)
- Python script for autonomous rover behaviour
- Interfaces with ROS navigation stack

---

## Repository Structure

```
Yuvaan-Electrical/
│
├── images/
│   ├── electronics_labelled.png     ← Labelled electronics bay
│   ├── yuvaan.jpeg                  ← Rover at IRC 2026
│   └── yuvaan_labelled.png          ← Labelled mechanical components
│
├── backup/                          ← Backup system code (Failsafe)
│
├── Drive_final/                     ← Final drive system firmware
│
├── dual_servo_controller/           ← 2 independent servo control
│
├── unified_controller/              ← Drive + 3 servos unified
│
├── yuvaan_controller/               ← Main ROS controller package
│
├── autonomus.py                     ← Autonomous behaviour script
│
├── CMakeLists.txt                   ← ROS package build configuration
│
├── CONTINUOUS_PUBLISHING.md         ← Explains 20Hz timer-based publishing design
│
└── README.md
```

---

## Hardware Stack

| Component | Part | Role |
|---|---|---|
| Main compute | NVIDIA Jetson Orin Nano | ROS, SLAM, autonomy |
| Backup comms MCU | ESP32 | 2.4 GHz backup link |
| Motor controller MCU | Arduino Uno | rosserial hardware bridge |
| Motor drivers | Cytron MDD20A | Drive motor control (24V) |
| DC-AC conversion | 12V → 230V inverter | AC peripherals |
| Servos | 360° continuous rotation | Camera and Antenna Joints |

---

## Arduino Setup

### Dependencies
Install via Arduino IDE Library Manager:
- `Rosserial Arduino Library`
- `CytronMotorDriver`

### Pin Mapping (Drive + Servo)
```
Left Motor Driver:   PWM → Pin 3,  DIR → Pin 2
Right Motor Driver:  PWM → Pin 5,  DIR → Pin 4
Servo 1 (D-pad):     Signal → Pin 9
Servo 2 (Stick X):   Signal → Pin 10
Servo 3 (Stick Y):   Signal → Pin 11
```

### Build & Flash
```bash
# Build the ROS package
cd ~/yuvaan_ws
catkin_make
source devel/setup.bash

# Regenerate Arduino ROS libraries
rosrun rosserial_arduino make_libraries.py .

# Upload Arduino sketch via Arduino IDE

# Launch the controller
roslaunch yuvaan_controller drive_servo.launch

# Run autonomous behaviour
rosrun yuvaan_controller autonomus.py
```

---

## Key Design Decisions

**Why 20Hz publishing rate?**  
Arduino has a 500ms timeout — if no command is received, it kills all motors. Publishing at 20Hz (every 50ms) keeps commands flowing even when joystick values don't change (holding a trigger steady). See [`CONTINUOUS_PUBLISHING.md`](CONTINUOUS_PUBLISHING.md) for full explanation.

**Why microsecond servo control?**  
`writeMicroseconds()` gives 1000 steps of resolution (1000–2000μs) vs only 180 steps with `write()`. This gives 5× finer speed control for precise manipulator operation.

**Why a custom PCB?**  
Point-to-point wiring on a competition rover is fragile and hard to debug in the field. The custom PCB centralizes all connections, makes subsystems hot-swappable, and eliminates loose wire failures during rough terrain traversal.

---

## Competition Result

🏆 **International Rover Challenge 2026, Udupi** — **Rank 18 / 100+ teams**
