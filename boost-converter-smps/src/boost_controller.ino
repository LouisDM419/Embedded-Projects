/**
 * Boost Converter Controller — 31.25 kHz
 * Louis-Marie Ebonyi | Arduino Uno (ATMega328P)
 *
 * 5.1V in → 11V out via direct Timer 2 register manipulation.
 * analogWrite() tops out at ~490 Hz which saturates the inductor.
 * Bypassing the HAL and setting CS20 alone removes the prescaler entirely.
 *
 * Wiring:
 *   Pin 3  → MOSFET gate (IRFZ44N)
 *   A0     → Vout sense (10k:2.2k divider, optional)
 *   Zener  → 1N5392 shunt across output for OVP
 */

#include <Arduino.h>

const uint8_t PWM_PIN    = 3;
const uint8_t VOUT_PIN   = A0;
const uint8_t LED_STATUS = 13;

// D = 1 - (Vin/Vout) = 1 - (5.1/11) ≈ 53%  →  OCR2B = 135
const uint8_t DUTY_CYCLE_TARGET = 135;
const uint8_t DUTY_MIN          = 80;
const uint8_t DUTY_MAX          = 200;

uint8_t  currentDuty   = DUTY_CYCLE_TARGET;
uint32_t lastPrintTime = 0;

void setup() {
  Serial.begin(9600);
  pinMode(PWM_PIN,    OUTPUT);
  pinMode(LED_STATUS, OUTPUT);
  pinMode(VOUT_PIN,   INPUT);

  // Fast PWM on Timer 2, no prescaler → ~31.25 kHz on Pin 3
  TIMSK2 = 0;
  TCCR2A = _BV(COM2B1) | _BV(WGM21) | _BV(WGM20);
  TCCR2B = _BV(CS20);
  OCR2B  = currentDuty;

  Serial.println(F("Boost Controller | 5.1V → 11V | 31.25 kHz"));
  Serial.println(F("+ / - to adjust duty | r to reset"));
}

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();
    if      (cmd == '+' && currentDuty < DUTY_MAX) currentDuty++;
    else if (cmd == '-' && currentDuty > DUTY_MIN) currentDuty--;
    else if (cmd == 'r')                            currentDuty = DUTY_CYCLE_TARGET;
    OCR2B = currentDuty;
    Serial.print(F("Duty: ")); Serial.print((currentDuty * 100) / 255); Serial.println(F("%"));
  }

  if (millis() - lastPrintTime >= 500) {
    lastPrintTime = millis();
    digitalWrite(LED_STATUS, !digitalRead(LED_STATUS));

    // Vout estimate via 10k:2.2k divider on A0
    float vSense = analogRead(VOUT_PIN) * (5.0f / 1023.0f);
    float vOut   = vSense * 5.545f;

    Serial.print(F("OCR2B=")); Serial.print(currentDuty);
    Serial.print(F("  D="));   Serial.print((currentDuty * 100) / 255);
    Serial.print(F("%  Vout≈")); Serial.print(vOut, 2); Serial.println(F("V"));
  }
}
