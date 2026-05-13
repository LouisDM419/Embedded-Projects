# Project Report: NE555 Astable Oscillator Circuits
**Author:** Louis-Marie Ebonyi | **Category:** Analog Electronics

---

## Overview

I built two separate 555 timer circuits in astable mode — one running at low frequency for visible LED blinking, and one at audio frequency for a piezo buzzer driver. Both share the same fundamental topology; the only difference is the RC component values. I used an Arduino Uno in measurement-only mode to log frequency and duty cycle in real time from the 555's output pin.

These weren't academic builds. The low-frequency oscillator served as a slow clock signal for debugging a logic circuit, and the audio-frequency version ended up driving the buzzer feedback in the parking lot project.

---

## How the Astable 555 Works

In astable mode the 555 never stops oscillating. It alternates between charging the timing capacitor through R_a + R_b and discharging it through R_b alone. The thresholds are fixed at 2/3 VCC (upper) and 1/3 VCC (lower).

```
Frequency:  f = 1.44 / ((Ra + 2·Rb) · C)
Duty cycle: D = (Ra + Rb) / (Ra + 2·Rb)
High time:  tHI = 0.693 · (Ra + Rb) · C
Low time:   tLO = 0.693 · Rb · C
```

One consequence of this topology: because R_a is always in the charge path but never in the discharge path, the duty cycle is always greater than 50%. Reaching exactly 50% or below requires a bypass diode across R_b to separate the charge and discharge paths.

---

## Build 1 — Low-Frequency Blinker (≈1.4 Hz)

**Components:** Ra = 10kΩ, Rb = 47kΩ, C = 10µF

```
f = 1.44 / ((10,000 + 94,000) × 0.00001)
f = 1.44 / 1.04  ≈  1.38 Hz
D = (10k + 47k) / (10k + 94k)  ≈  54.8%
```

At roughly one blink per second this was useful as a visual heartbeat — I used it to confirm a logic circuit was receiving clock pulses without needing an oscilloscope.

---

## Build 2 — Audio Buzzer Driver (≈6.9 kHz)

**Components:** Ra = 1kΩ, Rb = 10kΩ, C = 10nF

```
f = 1.44 / ((1,000 + 20,000) × 0.00000001)
f = 1.44 / 0.00021  ≈  6857 Hz
D = (1k + 10k) / (1k + 20k)  ≈  52.4%
```

I chose this frequency range because it's clearly audible without being fatiguing in a small room. The 555 output can source or sink up to 200mA, so it drove a small piezo directly with no transistor buffer needed.

---

## Arduino Frequency Measurement

I wanted to verify my calculated frequencies against actual measured values. The Arduino counts rising edges from the 555 output on D2 (INT0) over a one-second window:

```cpp
void onRisingEdge() { pulseCount++; }
attachInterrupt(digitalPinToInterrupt(FREQ_PIN), onRisingEdge, RISING);
```

After each one-second window, the count equals the frequency in Hz. `pulseIn()` gives the HIGH and LOW durations for duty cycle calculation.

The measured values were within 2-3% of calculated — the error coming mainly from electrolytic capacitor tolerance (±20% typical).

---

## Observations

**Decoupling matters.** Without a 100nF ceramic capacitor across the 555's VCC and GND pins, I saw frequency jitter of up to 15% on the higher-frequency build. The fast output transitions couple back into the supply rail. Adding the cap right at the chip pins cleaned this up immediately.

**Electrolytic vs. ceramic capacitors.** The 10µF electrolytic in Build 1 drifted slightly as it warmed up. For anything where frequency stability matters, a ceramic or film capacitor is the better choice — electrolytics have a loose temperature coefficient.

**Output current is generous.** At 200mA peak, the 555 output can directly drive LEDs, small buzzers, relay coils (with a flyback diode), and logic inputs without any buffer stage.

---

## Hardware

| Build | Ra | Rb | C | Target Frequency |
|-------|----|----|---|-----------------|
| 1 — Blinker | 10kΩ | 47kΩ | 10µF | 1.38 Hz |
| 2 — Buzzer | 1kΩ | 10kΩ | 10nF | 6.86 kHz |

**Measurement:** Arduino D2 (INT0 interrupt) ← 555 Output Pin 3

---

## References

- Texas Instruments — [NE555 Datasheet](https://www.ti.com/lit/ds/symlink/ne555.pdf)
- ATMega328P Datasheet — External Interrupts (INT0/INT1)

---

*Louis-Marie Ebonyi — Analog electronics, Jos Nigeria*
