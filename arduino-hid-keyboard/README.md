# Project Report: RFID Contactless PC Unlock
**Author:** Louis-Marie Ebonyi | **Category:** Embedded Systems & Hardware Security  
**Platform:** Arduino Uno (ATMega328P + ATMega16U2) + MFRC522 RFID

---

## Overview

I wanted a way to unlock my PC without typing a password — wave something near the computer, it unlocks. The result is a system where an RFID card (the kind used for building access) triggers the Arduino to automatically type my login password as if it were a keyboard. The PC sees a standard USB keyboard; I just tap a card.

The interesting part is that this required hacking the Arduino Uno at the firmware level — specifically reflashing the secondary chip (ATMega16U2) that normally handles USB-Serial communication, replacing it with a USB HID keyboard firmware. Once that's done, the Arduino speaks native USB keyboard to the OS.

---

## How It Works

There are two chips on the Arduino Uno. The ATMega328P is the main processor — it runs my sketch, reads the RFID module over SPI, and decides whether the card is authorized. The ATMega16U2 is a smaller chip that sits between the 328P and the USB port, normally translating serial data to USB-CDC for the Arduino IDE.

By reflashing the 16U2 with keyboard HID firmware, I converted that USB bridge into a keyboard emulator. Now when the 328P sends a character over its TX pin, the 16U2 forwards it to the host OS as a genuine USB keyboard keystroke. The OS has no way to distinguish it from a physical key press.

The full data path:

```
RFID card → RF field (13.56 MHz) → MFRC522 module
                                         │ SPI
                                         ▼
                                   ATMega328P
                                   Reads UID, checks match
                                         │ UART (TX pin 1)
                                         ▼
                                   ATMega16U2 (HID keyboard firmware)
                                         │ USB
                                         ▼
                                   Host OS — receives keystrokes
                                         │
                                         ▼
                                   Password typed → Enter → PC unlocked
```

---

## The 16U2 Reflash

This was the core hardware challenge. To put the 16U2 into firmware-update mode (DFU), I shorted the reset pin on the J2 ICSP header near the USB connector. The chip then disappears from Device Manager and reappears as an Atmel DFU device.

From there I used **Atmel FLIP** to load the keyboard HID firmware hex file. Once flashed and power-cycled, the board enumerates on the OS as a USB keyboard instead of a serial port — which also means the normal Arduino upload path over USB no longer works. I uploaded sketches to the 328P during development via a USBasp programmer through the main ICSP header.

To restore the board to normal Arduino mode, I repeated the DFU process and flashed the original `arduino-usbserial-atmega16u2.hex`.

---

## The RFID Side

The MFRC522 communicates over SPI. On the Arduino Uno, SPI uses fixed pins: SCK on D13, MOSI on D11, MISO on D12, and a configurable chip select — I used D10. The reset line goes to D9.

The MFRC522 runs at **3.3V**. This is a hard requirement — the module will be damaged on 5V. I powered it from the Arduino's 3.3V pin.

When a card enters the ~3cm RF field, the reader energizes it through electromagnetic induction, and the card broadcasts its UID back. The MFRC522 captures that UID and makes it available over SPI. I then compare those bytes against the hardcoded authorized UID:

```cpp
bool uidMatches(byte* uid, byte len) {
    if (len != AUTHORIZED_UID_LEN) return false;
    for (byte i = 0; i < len; i++)
        if (uid[i] != AUTHORIZED_UID[i]) return false;
    return true;
}
```

If it matches, `Keyboard.print()` types the password and `Keyboard.press(KEY_RETURN)` submits it.

---

## Enrollment

The first step with any new card is finding its UID. I run the sketch with a placeholder UID, tap the card, and read the printed bytes from Serial Monitor — then copy those into `AUTHORIZED_UID[]` and re-upload.

---

## Design Decisions

**3-second cooldown after each trigger.** Without this, a single card tap would trigger multiple unlock attempts in rapid succession. The cooldown ensures one clean trigger per intentional tap.

**200ms delay before typing.** If the OS isn't already showing the login screen when the card is tapped, the first characters get lost. A short delay gives the display time to render the password field before the keystrokes arrive.

**Plaintext password in firmware.** For personal use this is a reasonable tradeoff. A hardened version would use a challenge-response protocol — the card sends a cryptographic response to a nonce rather than triggering static password output.

---

## Hardware

| Component | Role |
|-----------|------|
| Arduino Uno | Main controller + USB HID via 16U2 reflash |
| MFRC522 | 13.56 MHz RFID reader (SPI) |
| Mifare 1K card | Authorization token (4-byte UID) |
| Green LED | Auth success indicator |
| Red LED | Card rejected indicator |

**SPI wiring:**  
`SDA(SS)→D10, SCK→D13, MOSI→D11, MISO→D12, RST→D9, VCC→3.3V`

---

## References

- [MFRC522 Arduino Library — miguelbalboa](https://github.com/miguelbalboa/rfid)
- [HoodLoader2 — Alternative 16U2 HID firmware](https://github.com/NicoHood/HoodLoader2)
- ATMega16U2 Datasheet — USB Device Controller
- MFRC522 Datasheet — SPI register map, ISO 14443 protocol

---

*Louis-Marie Ebonyi — Embedded systems hardware, Jos Nigeria*
