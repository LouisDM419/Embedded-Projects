/**
 * RFID Contactless PC Unlock
 * Louis-Marie Ebonyi | Arduino Uno + MFRC522
 *
 * The 16U2 USB chip is reflashed with keyboard HID firmware.
 * When my authorized card enters the RF field, the 328P reads
 * the UID over SPI, verifies it, then types my login password
 * as if it were a keyboard — PC unlocks with no manual input.
 *
 * SPI wiring: SS→D10, SCK→D13, MOSI→D11, MISO→D12, RST→D9
 * Note: MFRC522 runs on 3.3V — do not connect VCC to 5V.
 */

#include <SPI.h>
#include <MFRC522.h>
#include <Keyboard.h>

#define RST_PIN 9
#define SS_PIN  10

MFRC522 rfid(SS_PIN, RST_PIN);

// Replace with your card's UID (read it from Serial Monitor first)
const byte AUTHORIZED_UID[]   = {0xA3, 0x4F, 0x2B, 0x91};
const byte AUTHORIZED_UID_LEN = 4;

// Your login password — typed character by character via HID
const char* LOGIN_PASSWORD = "YourPasswordHere";

const uint8_t  LED_GREEN    = A0;
const uint8_t  LED_RED      = A1;
const uint16_t COOLDOWN_MS  = 3000;

uint32_t lastTrigger = 0;
bool     ready       = true;

bool uidMatches(byte* uid, byte len) {
  if (len != AUTHORIZED_UID_LEN) return false;
  for (byte i = 0; i < len; i++)
    if (uid[i] != AUTHORIZED_UID[i]) return false;
  return true;
}

void printUID(byte* uid, byte len) {
  Serial.print(F("UID: "));
  for (byte i = 0; i < len; i++) {
    if (uid[i] < 0x10) Serial.print(F("0"));
    Serial.print(uid[i], HEX);
    if (i < len - 1) Serial.print(F(" "));
  }
  Serial.println();
}

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();
  Keyboard.begin();
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED,   OUTPUT);
  digitalWrite(LED_GREEN, HIGH); delay(200); digitalWrite(LED_GREEN, LOW);
  Serial.println(F("Ready — tap your card."));
}

void loop() {
  if (!ready) {
    if (millis() - lastTrigger >= COOLDOWN_MS) ready = true;
    else return;
  }

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  printUID(rfid.uid.uidByte, rfid.uid.size);

  if (uidMatches(rfid.uid.uidByte, rfid.uid.size)) {
    Serial.println(F("Authorized — unlocking..."));
    digitalWrite(LED_GREEN, HIGH);
    delay(200);
    Keyboard.print(LOGIN_PASSWORD);
    delay(100);
    Keyboard.press(KEY_RETURN);
    delay(50);
    Keyboard.release(KEY_RETURN);
    digitalWrite(LED_GREEN, LOW);
  } else {
    Serial.println(F("Rejected."));
    for (uint8_t i = 0; i < 3; i++) {
      digitalWrite(LED_RED, HIGH); delay(100);
      digitalWrite(LED_RED, LOW);  delay(100);
    }
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  lastTrigger = millis();
  ready = false;
}
