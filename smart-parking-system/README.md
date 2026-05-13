# Project Report: Automated Parking Lot System
**Author:** Louis-Marie Ebonyi | **Category:** Embedded Systems & Sensor Networks  
**Context:** University of Jos — EEE Capstone Collaboration

---

## Overview

This was a collaborative final-year capstone project. My contribution was the sensor detection subsystem and the embedded C control logic — specifically, the code that reads the IR sensors, decides whether each parking slot is occupied or free, and controls the entry and exit barriers accordingly.

The system monitors six parking slots in real time, controls servo-driven barrier gates, displays live availability on a 16×2 LCD over I2C, and communicates slot state changes to an external display controller over UART. The entry gate has a hard interlock: it will not open if all slots are full.

---

## My Role

I wrote the sensor polling logic, the debounce algorithm, the slot state machine, and the gate control logic with its safety interlock. The other team members handled the overall hardware assembly, power supply, and the external display controller.

---

## The Sensor Problem

IR sensors are noisy in a real-world parking environment. Vehicle headlights sweeping past a sensor at night, vibration from nearby traffic, and even insects crossing the beam can all trigger false readings. A naive implementation that acts on every sensor change would open and close gates erratically.

My solution was a 50ms debounce window. A slot state only commits to changing when the sensor has held its reading consistently for at least 50 milliseconds:

```cpp
if (reading != lastReading[i]) debounceTimer[i] = millis();

if ((millis() - debounceTimer[i]) > DEBOUNCE_MS) {
    // Safe to commit — signal has been stable for 50ms
    slotState[i] = reading ? OCCUPIED : EMPTY;
}
```

This eliminated all the false triggers we saw during testing, including the ones caused by the servo motors briefly flickering the power rail when they moved.

I also used `INPUT_PULLUP` on all sensor pins. The sensors are wired active-LOW, meaning a LOW reading means a car is present. Using the internal pullup resistor means no external resistors on the sensor lines and a defined logic level even when a sensor is disconnected.

---

## The Gate Interlock

The most important correctness requirement: the entry gate must never open when all slots are full. A driver entering a full lot wastes time and causes congestion.

```cpp
void handleEntry() {
    if (digitalRead(ENTRY_PIN) == LOW && !entryOpen) {
        if (countAvailable() > 0) {
            entryGate.write(GATE_OPEN_DEG);
        } else {
            Serial.println(F("LOT:FULL"));
            // Gate stays closed — driver is signaled externally
        }
    }
}
```

The gate also auto-closes after a 3-second hold. This prevents the barrier staying up indefinitely if a vehicle stalls on the entry sensor.

---

## Serial Protocol

I designed a simple token-based UART protocol at 9600 baud so the Arduino could communicate with the external display controller without coupling the two systems tightly:

| Token | Meaning |
|-------|---------|
| `SLOT:N:OCC` | Slot N occupied |
| `SLOT:N:EMP` | Slot N empty |
| `GATE:ENTRY:OPEN` | Entry barrier raised |
| `LOT:FULL` | Entry denied |
| `SYSTEM:READY` | Boot complete |

---

## What I Learned

The servo library briefly disables interrupts during PWM generation. In early testing this caused missed IR sensor transitions — slots would get stuck in the wrong state. The debounce window incidentally buffered against this: by the time the servo finished and interrupts returned, the debounce period was still running, so the sensor state committed correctly.

`INPUT_PULLUP` is not optional. The first prototype had floating pins on disconnected sensor headers and the slot states were essentially random on startup. Grounding the pins through the internal pullup resolved this immediately.

---

## Hardware

| Component | Role |
|-----------|------|
| Arduino Uno (ATMega328P) | Main controller |
| IR sensor modules ×8 | 6 slot sensors + entry/exit |
| SG90 servo motors ×2 | Entry and exit gates |
| LCD 16×2 I2C (0x27) | Live slot count display |
| Green LED | Slots available |
| Red LED | Lot full |

---

*Louis-Marie Ebonyi — Sensor Logic & Embedded C Subsystem, University of Jos 2025*
