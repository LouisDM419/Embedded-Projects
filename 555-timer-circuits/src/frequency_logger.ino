/**
 * 555 Timer Frequency Logger
 * Louis-Marie Ebonyi | Arduino Uno
 *
 * Counts rising edges from the 555 output on D2 (INT0) over
 * a 1-second window to measure oscillation frequency.
 * pulseIn() gives duty cycle on a separate measurement pass.
 *
 * Connect 555 pin 3 → Arduino D2. That's the whole wiring.
 */

#include <Arduino.h>

const uint8_t  FREQ_PIN       = 2;
const uint16_t MEASURE_WIN_MS = 1000;

volatile uint32_t pulseCount = 0;
uint32_t windowStart = 0;

void onRisingEdge() { pulseCount++; }

float measureDutyCycle() {
  uint32_t hi = pulseIn(FREQ_PIN, HIGH, 100000UL);
  uint32_t lo = pulseIn(FREQ_PIN, LOW,  100000UL);
  if (hi + lo == 0) return 0.0f;
  return (float)hi / (float)(hi + lo) * 100.0f;
}

void setup() {
  Serial.begin(9600);
  pinMode(FREQ_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(FREQ_PIN), onRisingEdge, RISING);
  windowStart = millis();
  Serial.println(F("Time(ms)\tFreq(Hz)\tDuty(%)"));
}

void loop() {
  if (millis() - windowStart < MEASURE_WIN_MS) return;

  noInterrupts();
  uint32_t count = pulseCount;
  pulseCount = 0;
  interrupts();

  Serial.print(millis()); Serial.print(F("\t"));
  Serial.print(count);    Serial.print(F("\t"));
  Serial.println(measureDutyCycle(), 1);

  windowStart = millis();
}
