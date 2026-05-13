/**
 * Automated Parking Lot — Sensor Logic & Gate Control
 * Louis-Marie Ebonyi | Arduino Uno (ATMega328P)
 * Capstone contribution: sensor subsystem + gate interlock
 *
 * Slot pins use INPUT_PULLUP — sensors are active-LOW.
 * 50ms debounce window rejects headlight flashes and vibration.
 * Entry gate only opens when at least one slot is free.
 */

#include <Arduino.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define TOTAL_SLOTS      6
#define DEBOUNCE_MS      50
#define GATE_OPEN_DEG    90
#define GATE_CLOSED_DEG  0
#define GATE_HOLD_MS     3000

const uint8_t SLOT_PINS[TOTAL_SLOTS] = {2, 3, 4, 5, 6, 7};
const uint8_t ENTRY_PIN = 8, EXIT_PIN = 11;
const uint8_t ENTRY_SERVO = 9, EXIT_SERVO = 10;
const uint8_t LED_GREEN = A0, LED_RED = A1;

enum SlotState : uint8_t { EMPTY = 0, OCCUPIED = 1 };
SlotState slotState[TOTAL_SLOTS];
bool      lastReading[TOTAL_SLOTS];
uint32_t  debounceTimer[TOTAL_SLOTS];

Servo entryGate, exitGate;
bool  entryOpen = false, exitOpen = false;
uint32_t entryTimer = 0, exitTimer = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);

uint8_t countAvailable() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) if (slotState[i] == EMPTY) n++;
  return n;
}

void updateSlots() {
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) {
    bool reading = (digitalRead(SLOT_PINS[i]) == LOW);
    if (reading != lastReading[i]) debounceTimer[i] = millis();

    if ((millis() - debounceTimer[i]) > DEBOUNCE_MS) {
      SlotState s = reading ? OCCUPIED : EMPTY;
      if (s != slotState[i]) {
        slotState[i] = s;
        Serial.print(F("SLOT:")); Serial.print(i + 1);
        Serial.println(s == OCCUPIED ? F(":OCC") : F(":EMP"));
      }
    }
    lastReading[i] = reading;
  }
}

void handleEntry() {
  if (digitalRead(ENTRY_PIN) == LOW && !entryOpen) {
    if (countAvailable() > 0) {
      entryGate.write(GATE_OPEN_DEG);
      entryOpen = true; entryTimer = millis();
      Serial.println(F("GATE:ENTRY:OPEN"));
    } else {
      Serial.println(F("LOT:FULL"));
    }
  }
  if (entryOpen && millis() - entryTimer >= GATE_HOLD_MS) {
    entryGate.write(GATE_CLOSED_DEG);
    entryOpen = false;
  }
}

void handleExit() {
  if (digitalRead(EXIT_PIN) == LOW && !exitOpen) {
    exitGate.write(GATE_OPEN_DEG);
    exitOpen = true; exitTimer = millis();
  }
  if (exitOpen && millis() - exitTimer >= GATE_HOLD_MS) {
    exitGate.write(GATE_CLOSED_DEG);
    exitOpen = false;
  }
}

void setup() {
  Serial.begin(9600);
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) {
    pinMode(SLOT_PINS[i], INPUT_PULLUP);
    slotState[i] = EMPTY; lastReading[i] = false; debounceTimer[i] = 0;
  }
  pinMode(ENTRY_PIN, INPUT_PULLUP); pinMode(EXIT_PIN, INPUT_PULLUP);
  pinMode(LED_GREEN, OUTPUT);       pinMode(LED_RED, OUTPUT);
  entryGate.attach(ENTRY_SERVO);    exitGate.attach(EXIT_SERVO);
  entryGate.write(GATE_CLOSED_DEG); exitGate.write(GATE_CLOSED_DEG);
  lcd.init(); lcd.backlight();
  Serial.println(F("SYSTEM:READY"));
}

void loop() {
  updateSlots();
  uint8_t avail = countAvailable();
  digitalWrite(LED_GREEN, avail > 0);
  digitalWrite(LED_RED,   avail == 0);
  lcd.setCursor(0, 0); lcd.print(F("PARKING SYSTEM  "));
  lcd.setCursor(0, 1);
  lcd.print(F("Avail: ")); lcd.print(avail); lcd.print(F("/")); lcd.print(TOTAL_SLOTS); lcd.print(F("   "));
  handleEntry();
  handleExit();
}
