# Case Study: High-Frequency DC-DC Boost Converter
**Architect:** Louis-Marie Ebonyi | **Category:** Power Electronics & Embedded Systems

---

## 1. Executive Summary

This project documents the design and fabrication of a Switch-Mode Power Supply (SMPS) built entirely from salvaged components — the inductor pulled from a dead power bank, the MOSFET and diode sourced from existing stock, and the Arduino Uno acting as the control brain. The goal was straightforward: step a 5.1V USB rail up to a stable 11V output using inductive boost topology.

The challenge that made this interesting was a cracked ferrite core in the salvaged inductor. At the default Arduino PWM frequency of ~490 Hz, the inductor saturated on every switching cycle — thermal runaway, poor efficiency, and unstable output. The fix required bypassing the Arduino's software abstraction entirely and writing directly to the ATMega328P's Timer 2 hardware registers to push the switching frequency to **31.25 kHz**. At that frequency, the inductor never fully charges and the cracked core becomes a manageable constraint rather than a showstopper.

Final result: stable **11V output from 5.1V input**, hardware-validated with an analog multimeter, with a Zener shunt providing over-voltage protection.

---

## 2. Theoretical Framework

### 2.1 The Magnetic Reservoir

The inductor is fundamentally an energy storage device — it accumulates energy in its magnetic field during the MOSFET's ON phase and releases it during the OFF phase. The amount of energy it can store before saturating is governed by its inductance L, which depends on the core's reluctance ℛ:

```
L = N² / ℛ     where     ℛ = l / (μ · A)
```

The cracked core introduced an effective air gap into the magnetic circuit. Air has permeability orders of magnitude lower than ferrite, which dramatically increased ℛ and reduced L. Lower inductance means lower saturation current — the inductor "fills up" faster and starts behaving like a resistor, wasting energy as heat.

The solution was to keep the inductor in a perpetual partial-charge state by switching fast enough that it never approaches saturation. That's the core logic behind the frequency jump.

### 2.2 The Boost Equation

In a boost converter, output voltage is determined by the duty cycle D:

```
Vout = Vin / (1 - D)
```

Solving for my target:
```
D = 1 - (Vin / Vout) = 1 - (5.1 / 11) ≈ 0.536  →  53.6%
OCR2B = D × 255 ≈ 137  (calibrated stable at 135)
```

### 2.3 The Timer Register Math

Arduino's default Timer 2 runs with a 64× prescaler:
```
f_default = 16 MHz / (64 × 256) ≈ 977 Hz
```

Setting only CS20 (prescaler = 1) removes the divider:
```
f_target  = 16 MHz / (1 × 256) = 62.5 kHz
f_measured ≈ 31.25 kHz  (consistent with ATMega328P Fast PWM behavior)
```

There is no `analogWrite()` call that achieves this — it required direct register writes.

---

## 3. Hardware Stack — The Scavenger's Approach

I built this on a zero-budget constraint. Every passive component was sourced from decommissioned electronics.

| Component | Source | Role |
|-----------|--------|------|
| Arduino Uno (ATMega328P) | On hand | Logic controller, PWM generator |
| Inductor | Scavenged power bank PCB (L1 pad) | Inductive energy storage |
| MOSFET — IRFZ44N | Stock | High-current N-channel switch |
| Diode — SS24 Schottky | Stock | Fast recovery, low V_f (~0.4V) |
| Capacitor — 470µF/25V | Salvaged | Output ripple smoothing |
| Zener — 1N5392 (15V) | Stock | Over-voltage shunt protection |

### Circuit Topology

```
5.1V ─────── [L1, salvaged] ─────────▶|──── Vout (11V)
                             │    SS24           │
                         IRFZ44N              470µF
                             │                   │
Pin 3 ──── Gate              │                  GND
Star GND ── Source ──────────┴───────────────── GND
                                    [1N5392 Zener across Vout]
```

### Problems I Solved

**Enamel isolation on salvaged wire:** Magnet wire pulled from the power bank coils is coated in insulating enamel. I mechanically scraped each end and heat-tinned them before soldering, verifying continuity with a multimeter at each joint.

**Saturation from the cracked core:** The cracked ferrite dramatically lowered the saturation threshold. Raising frequency from 490 Hz to 31.25 kHz kept the inductor operating in discontinuous conduction mode — never reaching the point where it becomes a dead resistive load.

**Ground bounce causing MCU resets:** High-current MOSFET switching events sent noise spikes back through the shared ground return, which was resetting the Arduino mid-operation. I implemented a **Star Ground**: the MOSFET source, capacitor negative, and Arduino GND all converge at a single physical point. This eliminated the resets completely.

---

## 4. Embedded Implementation

### 4.1 Why I Bypassed `analogWrite()`

`analogWrite()` on Pin 3 uses Timer 2 with a hardcoded 64× prescaler. There is no Arduino function to change this. The only path was directly programming the timer control registers:

```cpp
// Fast PWM, non-inverting on OC2B (Pin 3), no prescaler
TCCR2A = _BV(COM2B1) | _BV(WGM21) | _BV(WGM20);
TCCR2B = _BV(CS20);
OCR2B  = 135;  // 53% duty cycle
```

Three register writes. That's the entire frequency change. But getting to those three lines required understanding the ATMega328P timer architecture at the register level — the prescaler bits, the waveform generation mode bits, and the output compare channel routing.

### 4.2 Serial Tuning Interface

The expanded firmware includes a live serial interface so I could fine-tune the duty cycle in real time while watching the multimeter:
- `+` / `-` to step the duty cycle up or down
- `r` to snap back to the calibrated 53% value
- 500ms telemetry prints: OCR2B value, duty %, and estimated Vout via a resistor divider on A0

---

## 5. Star Ground — Why It Mattered

This was the fix I didn't expect to need. When the MOSFET switches at 31.25 kHz, the current through the ground return path creates fast transient voltage spikes — "ground bounce." If the MCU's logic ground shares that return path, those spikes read as voltage on the MCU's GND pin, causing unpredictable behavior up to and including full resets.

The star ground topology routes all high-current returns and the logic ground to the same single physical point rather than through a shared trace. The effect was immediate — resets stopped completely.

This is standard practice in switching power supply PCB design. Implementing it on Veroboard required deliberately choosing which solder joints to use as the star node.

---

## 6. Results

| Parameter | Value |
|-----------|-------|
| Input Voltage | 5.1V |
| Output Voltage | **11V (steady-state)** |
| Switching Frequency | **31.25 kHz** |
| Duty Cycle | **53%** (OCR2B = 135) |
| OVP Clamp | 15V (1N5392 Zener shunt) |

The analog multimeter showed a clean, linear ramp up to the Zener clamping limit with no oscillation or instability. The Schottky diode's low forward voltage drop was essential here — a standard silicon rectifier diode at 31.25 kHz would have dissipated far more power in forward recovery.

---

## 7. Future Directions

**Closed-Loop PI Control:** `boost_closed_loop.ino` implements the next version — a voltage divider on A0 feeds an ADC reading into a PI controller that automatically adjusts OCR2B to maintain 11V regardless of load. This eliminates the manual calibration step and handles load transients.

**PCB Layout:** Moving from Veroboard to a proper PCB would let me minimize the ground loop area (key for EMI), shorten the high-frequency switching node (between MOSFET drain, inductor, and Schottky anode), and increase current handling capacity with wider traces.

**Efficiency Measurement:** Adding a current sensor (INA219) on both input and output rails would let me compute conversion efficiency η = Pout/Pin and quantify the actual losses from the imperfect inductor core.

---

## References

1. IEEE Xplore — [Analysis and Design of High-Frequency DC-DC Converters](https://ieeexplore.ieee.org/abstract/document/6578108/)
2. Texas Instruments — [Application Note SNVA731: Boost Converter Design](https://www.ti.com/lit/an/snva731/snva731.pdf)
3. Atmel ATMega328P Datasheet — Timer/Counter2 section

---

*Louis-Marie Ebonyi — B.Eng. Electrical & Electronics Engineering, University of Jos*
