/**
 * Boost Converter — Closed-Loop PI Controller (v2)
 * Louis-Marie Ebonyi | Status: Development
 *
 * Uses a voltage divider on A0 to sense Vout and run a PI loop
 * to regulate to 11V automatically under varying load.
 *
 * Divider: R1=10kΩ, R2=2.2kΩ → ratio ≈ 0.1803
 * I dropped the D term — the ADC is too noisy near the MOSFET.
 */

#include <Arduino.h>

const uint8_t PWM_PIN  = 3;
const uint8_t VOUT_PIN = A0;

const float TARGET_VOUT = 11.0f;
const float DIV_RATIO   = 2200.0f / 12200.0f;
const float Kp = 5.0f;
const float Ki = 0.8f;
const uint8_t DUTY_MIN = 60, DUTY_MAX = 200;

float    integralError = 0.0f;
uint8_t  duty          = 135;
uint32_t lastControl   = 0;

float readVout() {
  return (analogRead(VOUT_PIN) * (5.0f / 1023.0f)) / DIV_RATIO;
}

void setup() {
  Serial.begin(9600);
  pinMode(PWM_PIN, OUTPUT);
  TIMSK2 = 0;
  TCCR2A = _BV(COM2B1) | _BV(WGM21) | _BV(WGM20);
  TCCR2B = _BV(CS20);
  OCR2B  = duty;
  Serial.println(F("PI Boost Controller | Target: 11V"));
}

void loop() {
  if (millis() - lastControl < 20) return;
  lastControl = millis();

  float error = TARGET_VOUT - readVout();

  // Anti-windup: only integrate when not saturated
  if (duty != DUTY_MIN && duty != DUTY_MAX)
    integralError += error * 0.02f;

  int16_t newDuty = (int16_t)duty + (int16_t)((Kp * error + Ki * integralError) * 0.5f);
  duty  = (uint8_t)constrain(newDuty, DUTY_MIN, DUTY_MAX);
  OCR2B = duty;

  Serial.print(F("Vout=")); Serial.print(readVout(), 2);
  Serial.print(F("V  Err=")); Serial.print(error, 3);
  Serial.print(F("  D=")); Serial.print((duty * 100) / 255); Serial.println(F("%"));
}
