/*
 * RFID Home Security System
 * LCD নেই — PIR Sensor যোগ করা হয়েছে
 *
 * ── কাজের ধরন ─────────────────────────────────────────────
 *  ✅ সঠিক RFID কার্ড → Servo খুলবে + Green LED + ১ বার বিপ
 *  ❌ ভুল RFID কার্ড  → Red LED + ৩ বার বিপ
 *  👁️ PIR motion detect → Buzzer বাজবে + Red LED জ্বলবে
 *
 * ── ওয়্যারিং ──────────────────────────────────────────────
 *
 *  MFRC522 RFID:
 *    3.3V → Arduino 3.3V  (৫V দিলে নষ্ট হবে!)
 *    GND  → GND
 *    SDA  → পিন 10
 *    MOSI → পিন 11
 *    MISO → পিন 12
 *    SCK  → পিন 13
 *
 *  Servo Motor:
 *    হলুদ → পিন 9
 *    লাল  → 5V
 *    বাদামি → GND
 *
 *  Buzzer:
 *    + → পিন 8
 *    – → GND
 *
 *  PIR HW-416A:
 *    VCC → 5V
 *    GND → GND
 *    OUT → পিন 6
 *
 *  Green LED:
 *    + (লম্বা পা) → পিন A0
 *    – (ছোট পা)  → 220Ω → GND
 *
 *  Red LED:
 *    + (লম্বা পা) → পিন A1
 *    – (ছোট পা)  → 220Ω → GND
 */

#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>

// ── পিন নম্বর ─────────────────────────────────────────────
#define SS_PIN      10
#define SERVO_PIN    9
#define BUZZER_PIN   8
#define PIR_PIN      6
#define GREEN_LED   A0
#define RED_LED     A1

MFRC522 rfid(SS_PIN, MFRC522::UNUSED_PIN);
Servo doorServo;

// ── সার্ভো অ্যাঙ্গেল ──────────────────────────────────────
const int LOCKED_ANGLE   = 0;
const int UNLOCKED_ANGLE = 90;

// ── দরজা কতক্ষণ খোলা থাকবে ──────────────────────────────
const unsigned long ACCESS_DELAY = 5000;

// ── অনুমোদিত কার্ডের UID ─────────────────────────────────
const byte AUTHORIZED_UIDS[][4] = {
  { 0xF2, 0x01, 0x03, 0x07 },  // কার্ড ১ — তোমার UID দিয়ে বদলাও
  { 0x11, 0x22, 0x33, 0x44 },  // কার্ড ২ — তোমার UID দিয়ে বদলাও
};
const int NUM_AUTHORIZED = sizeof(AUTHORIZED_UIDS) / sizeof(AUTHORIZED_UIDS[0]);

// ── সহায়ক ফাংশন ──────────────────────────────────────────

bool uidMatch(byte *uid, const byte *ref) {
  for (int i = 0; i < 4; i++)
    if (uid[i] != ref[i]) return false;
  return true;
}

bool isAuthorized(byte *uid) {
  for (int i = 0; i < NUM_AUTHORIZED; i++)
    if (uidMatch(uid, AUTHORIZED_UIDS[i])) return true;
  return false;
}

void printUID(byte *uid, byte size) {
  Serial.print("কার্ড UID:");
  for (byte i = 0; i < size; i++) {
    Serial.print(uid[i] < 0x10 ? " 0" : " ");
    Serial.print(uid[i], HEX);
  }
  Serial.println();
}

// ১ বার বিপ — সঠিক কার্ড
void beepSuccess() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(200);
  digitalWrite(BUZZER_PIN, LOW);
}

// ৩ বার বিপ — ভুল কার্ড
void beepFail() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

// লম্বা বিপ — PIR motion
void beepMotion() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(500);
  digitalWrite(BUZZER_PIN, LOW);
}

void standbyLED() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);  // স্ট্যান্ডবাইতে Red জ্বলবে
}

void grantAccess() {
  Serial.println("ACCESS GRANTED — দরজা খুলছে");

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);
  beepSuccess();

  doorServo.write(UNLOCKED_ANGLE);
  delay(ACCESS_DELAY);
  doorServo.write(LOCKED_ANGLE);

  Serial.println("দরজা বন্ধ হয়েছে");
  standbyLED();
}

void denyAccess() {
  Serial.println("ACCESS DENIED — ভুল কার্ড");

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);
  beepFail();

  delay(2000);
  standbyLED();
}

void motionDetected() {
  digitalWrite(RED_LED, HIGH);
  beepMotion();
  delay(500);
  beepMotion();
  delay(1000);
  standbyLED();
}

// ── Setup ─────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(PIR_PIN, INPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  SPI.begin();
  rfid.PCD_Init();

  doorServo.attach(SERVO_PIN);
  doorServo.write(LOCKED_ANGLE);

  // PIR ক্যালিব্রেট হতে ৩০ সেকেন্ড লাগে
  Serial.println("PIR ক্যালিব্রেট হচ্ছে... ৩০ সেকেন্ড অপেক্ষা করো");
  delay(30000);

  Serial.println("সিস্টেম রেডি! কার্ড স্ক্যান করো।");
  standbyLED();
}

// ── Loop ──────────────────────────────────────────────────
void loop() {

  // PIR চেক — কেউ আসছে কিনা
  if (digitalRead(PIR_PIN) == HIGH) {
    motionDetected();
  }

  // RFID চেক
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial())   return;

  printUID(rfid.uid.uidByte, rfid.uid.size);

  if (isAuthorized(rfid.uid.uidByte)) {
    grantAccess();
  } else {
    denyAccess();
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}
