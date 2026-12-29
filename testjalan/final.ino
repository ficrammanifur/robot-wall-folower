#include <Servo.h>

#define MOTOR_ENA 11
#define MOTOR_IN1 8
#define MOTOR_IN2 9
#define MOTOR_ENB 5
#define MOTOR_IN3 6
#define MOTOR_IN4 7
#define SERVO_PIN 3
#define RELAY_PIN 4
#define RELAY_ON  LOW
#define RELAY_OFF HIGH
#define FLAME_LEFT_PIN  A5
#define FLAME_FRONT_PIN A4
#define FLAME_RIGHT_PIN A3

// ===== AMBANG BATAS (dari kalibrasi A4) =====
// Idle = 678, api lumayan dekat = 533-587, api dekat = 275-478, sangat dekat = 119-270
#define API_JAUH   600   // di bawah ini = api terdeteksi
#define API_DEKAT  300   // di bawah ini = api dekat -> berhenti & semprot
#define API_AMAN   200   // di bawah ini = terlalu dekat -> mundur dulu
#define API_PADAM  500   // di atas ini = api dianggap padam

// ===== SETELAN GERAK =====
#define SPEED_KANAN 140
#define SPEED_KIRI  140
#define WAKTU_MAJU   100
#define WAKTU_BELOK  120
#define JEDA         100

Servo myServo;
int posServo = 90, arahSapu = 3;
int arahTerakhir = 0;
unsigned long waktuSamping = 0, waktuServo = 0;
bool modeAuto = true, sapu = false;

// ==========================
// FILTER SENSOR (rata-rata 5 sampel)
// ==========================
int bacaSensor(int pin) {
  long total = 0;
  for (int i = 0; i < 5; i++) {
    total += analogRead(pin);
    delay(2);
  }
  return total / 5;
}

// arah: 1 = maju, -1 = mundur, 0 = stop
void motor(int kanan, int kiri) {
  digitalWrite(MOTOR_IN1, kanan > 0);
  digitalWrite(MOTOR_IN2, kanan < 0);
  digitalWrite(MOTOR_IN4, kiri > 0);
  digitalWrite(MOTOR_IN3, kiri < 0);
  analogWrite(MOTOR_ENA, kanan ? SPEED_KANAN : 0);
  analogWrite(MOTOR_ENB, kiri ? SPEED_KIRI : 0);
}

void tunggu(unsigned long lama) {
  unsigned long mulai = millis();
  while (millis() - mulai < lama) {
    if (sapu && millis() - waktuServo >= 30) {
      waktuServo = millis();
      posServo += arahSapu;
      if (posServo >= 120 || posServo <= 60) arahSapu = -arahSapu;
      myServo.write(posServo);
    }
  }
}

void langkah(int kanan, int kiri, int lama) {
  motor(kanan, kiri);
  tunggu(lama);
  motor(0, 0);
  tunggu(JEDA);
}

// ==========================
// MUNDUR SAMPAI JARAK AMAN
// ==========================
void mundurAman() {
  Serial.println("API TERLALU DEKAT -> MUNDUR SAMPAI AMAN");

  unsigned long mulai = millis();
  unsigned long aman = millis();

  while (millis() - aman < 300 && millis() - mulai < 4000) {
    int F = bacaSensor(FLAME_FRONT_PIN);

    if (F < API_AMAN) {
      motor(-1, -1);
      aman = millis();
    } else {
      motor(0, 0);
    }

    if (Serial.available()) {
      char c = Serial.read();
      if (c == 'x' || c == 'X') {
        modeAuto = false;
        break;
      }
    }

    tunggu(20);
  }

  motor(0, 0);
  tunggu(200);
}

// ==========================
// FASE PADAMKAN API
// ==========================
void padamkan() {
  motor(0, 0);
  digitalWrite(RELAY_PIN, RELAY_ON);
  sapu = true;

  unsigned long mulai = millis();
  unsigned long adaApi = millis();

  while (millis() - adaApi < 2000 && millis() - mulai < 10000) {
    if (bacaSensor(FLAME_FRONT_PIN) < API_PADAM) {
      adaApi = millis();
    }

    if (Serial.available()) {
      char c = Serial.read();
      if (c == 'x' || c == 'X') {
        modeAuto = false;
        break;
      }
    }

    tunggu(20);
  }

  digitalWrite(RELAY_PIN, RELAY_OFF);
  sapu = false;
  motor(0, 0);
  tunggu(300);
}

void setup() {
  Serial.begin(9600);
  pinMode(MOTOR_ENA, OUTPUT);
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(MOTOR_ENB, OUTPUT);
  pinMode(MOTOR_IN3, OUTPUT);
  pinMode(MOTOR_IN4, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);
  myServo.attach(SERVO_PIN);
  myServo.write(posServo);
  motor(0, 0);
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'x' || c == 'X') modeAuto = false;
    if (c == 'g' || c == 'G') modeAuto = true;
  }

  if (!modeAuto) {
    motor(0, 0);
    digitalWrite(RELAY_PIN, RELAY_OFF);
    sapu = false;
    return;
  }

  int L = bacaSensor(FLAME_LEFT_PIN);
  int F = bacaSensor(FLAME_FRONT_PIN);
  int R = bacaSensor(FLAME_RIGHT_PIN);

  // ==========================
  // 1. API TERLALU DEKAT -> MUNDUR DULU
  // ==========================
  if (F < API_AMAN) {
    arahTerakhir = 0;
    mundurAman();
    return;
  }

  // ==========================
  // 2. API DEKAT -> PADAMKAN
  // ==========================
  if (F < API_DEKAT) {
    arahTerakhir = 0;
    padamkan();
    return;
  }

  // ==========================
  // 3. API DI DEPAN (masih jauh) -> MAJU + sapu
  // ==========================
  sapu = (F < API_JAUH);
  if (!sapu && posServo != 90) {
    posServo = 90;
    myServo.write(posServo);
  }

  if (F < API_JAUH) {
    arahTerakhir = 0;
    langkah(1, 1, WAKTU_MAJU);
    return;
  }

  // ==========================
  // 4. API DI KIRI / KANAN -> BELOK
  // ==========================
  if (L < API_JAUH || R < API_JAUH) {
    arahTerakhir = (L < R) ? 1 : -1;
    waktuSamping = millis();
  } else if (millis() - waktuSamping > 1500) {
    arahTerakhir = 0;
  }

  if (arahTerakhir == 1)       langkah(1, -1, WAKTU_BELOK);
  else if (arahTerakhir == -1) langkah(-1, 1, WAKTU_BELOK);
  else motor(0, 0);
}
