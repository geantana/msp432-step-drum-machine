# MSP432 Step Drum Machine

An embedded 4-channel, 16-step drum machine built with an MSP432P401R LaunchPad, an Educational BoosterPack MKII, a 4x4 button matrix, and two cascaded 74HC595 shift registers.

This project was developed for the INF340 Microprocessors course. It demonstrates how a small microcontroller system can combine real-time input scanning, compact pattern storage, LED output expansion, LCD feedback, tempo control, and buzzer-based sound generation in a single interactive device.

## Project Highlights

- 4 independent drum channels: kick, snare, closed hi-hat, and open hi-hat.
- 16-step sequencer controlled through a physical 4x4 button matrix.
- 16 LEDs driven through two 74HC595 shift registers using only three MSP432 output pins.
- Real-time play/stop, channel selection, and tempo adjustment.
- LCD interface that displays playback state, BPM, selected channel, and all channel patterns.
- `millis()`-based sequencing so the system can keep scanning inputs while the rhythm is running.
- Bit-level pattern representation using `uint16_t`, where each bit corresponds to one sequencer step.

## System Architecture

```mermaid
flowchart LR
    Matrix["4x4 Button Matrix\nStep Input"] --> MSP["MSP432P401R\nFirmware"]
    Buttons["BoosterPack Buttons\nChannel + Play/Stop"] --> MSP
    Joystick["BoosterPack Joystick\nTempo Control"] --> MSP
    MSP --> LCD["BoosterPack LCD\nStatus + Patterns"]
    MSP --> Shift["2 x 74HC595\nSerial-to-Parallel Output"]
    Shift --> LEDs["16 LED Sequencer\nPattern + Cursor"]
    MSP --> Buzzer["BoosterPack Buzzer\nDrum Voices"]
```

The firmware is organized around one main control loop. Each iteration reads the physical controls, updates state variables when an input edge is detected, advances the sequencer when the calculated step duration has elapsed, and refreshes the relevant outputs. This keeps the design simple while still allowing the device to respond during playback.

## Hardware Overview

| Component | Purpose |
|---|---|
| MSP432P401R LaunchPad | Main microcontroller board |
| Educational BoosterPack MKII | LCD, joystick, buttons, and buzzer |
| 4x4 tactile button matrix | Step programming interface |
| 2 x 74HC595 shift registers | Expands three GPIO signals into 16 LED outputs |
| 16 LEDs with resistors | Visual step sequencer line |
| Breadboard and jumper wires | Prototype wiring |

## Pin Map

| Function | MSP432 Pin |
|---|---:|
| Matrix row 1 | 6 |
| Matrix row 2 | 8 |
| Matrix row 3 | 9 |
| Matrix row 4 | 10 |
| Matrix column 1 | 11 |
| Matrix column 2 | 12 |
| Matrix column 3 | 18 |
| Matrix column 4 | 19 |
| 74HC595 data | 27 |
| 74HC595 clock | 28 |
| 74HC595 latch | 29 |
| BoosterPack Button Two | 32 |
| BoosterPack Button One | 33 |
| BoosterPack buzzer | 40 |
| BoosterPack joystick Y axis | 26 |

## Firmware Design

Each drum channel is stored as a 16-bit pattern:

```cpp
uint16_t patternKick = 0;
uint16_t patternSnare = 0;
uint16_t patternHat = 0;
uint16_t patternOpenHat = 0;
```

This representation is compact and efficient. Step 1 is stored in bit 0, step 2 in bit 1, and so on up to step 16. When the user presses a matrix button, the firmware toggles the corresponding bit of the selected channel with an XOR operation. During playback, the sequencer checks the active bit for each channel at the current step and triggers the matching buzzer tone.

The LED line shows the selected channel pattern. While playback is active, the current step is also OR-ed into the LED value as a visual cursor:

```cpp
uint16_t shown = getSelectedPattern();
if (playing) {
  shown |= (1 << currentStep);
}
writeLeds(shown);
```

This choice separates sound logic from display logic. The cursor helps the user follow the rhythm, but it does not modify the stored pattern.

## User Controls

| Control | Behavior |
|---|---|
| 4x4 matrix buttons | Toggle steps 1-16 for the selected channel |
| BoosterPack Button One | Cycle through kick, snare, closed hi-hat, and open hi-hat |
| BoosterPack Button Two | Toggle play/stop |
| Joystick Y axis | Increase or decrease BPM between 60 and 200 |
| LCD | Show playback state, BPM, selected channel, and pattern summaries |
| 16 LEDs | Show the selected channel pattern and playback cursor |

## Timing Model

The sequencer uses a sixteenth-note grid. A step duration is derived from the current BPM:

```cpp
return 60000UL / (unsigned long)bpm / 4UL;
```

At 120 BPM, one step lasts approximately 125 ms. The loop compares `millis()` against the previous step timestamp instead of blocking the system with a long delay. As a result, the firmware can keep reading buttons, scanning the joystick, and updating LEDs while the sequencer is running.

## Repository Structure

```text
.
├── README.md
└── firmware
    └── MSP432StepDrumMachine
        └── MSP432StepDrumMachine.ino
```

## Running the Project

1. Install Energia or an MSP432-compatible Arduino-style development environment.
2. Connect the MSP432P401R LaunchPad and Educational BoosterPack MKII.
3. Wire the button matrix, two 74HC595 shift registers, and 16 LEDs according to the pin map above.
4. Open `firmware/MSP432StepDrumMachine/MSP432StepDrumMachine.ino`.
5. Select the correct MSP432 board and serial port.
6. Upload the sketch.
7. Use the physical controls to program a rhythm pattern and adjust playback.

## Engineering Challenges Solved

- Reduced GPIO usage by controlling 16 LEDs through two serial shift registers.
- Implemented matrix scanning with internal pull-ups to read 16 physical buttons through 8 pins.
- Avoided repeated toggles on held buttons using edge-detection state variables.
- Prevented LCD refresh operations from slowing the sequencer by redrawing the screen only on meaningful state changes.
- Worked within the limits of a single buzzer by mapping drum channels to distinct frequencies and durations.

## What This Project Demonstrates

This project demonstrates practical embedded systems work rather than only isolated microcontroller examples. It combines hardware wiring, low-level digital I/O, bitwise data modeling, event-driven input handling, display updates, and time-sensitive output behavior. Those are the same categories of reasoning needed in firmware development, prototyping, hardware debugging, and interactive embedded product work.

