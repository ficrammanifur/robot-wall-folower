#include <Servo.h>

#define SERVO_PIN 3
#define RELAY_PIN 4

// === PIN Flame Sensor ===
#define FLAME_LEFT_PIN   A5
#define FLAME_FRONT_PIN  A4
#define FLAME_RIGHT_PIN  A3

// Ambang batas api
#define API_JAUH_THRESHOLD  500   // di atas ini = tidak ada api
#define API_TEPAT_DEPAN      50   // di bawah ini = api sangat dekat

// === Rentang sapuan servo per posisi api ===
#define SERVO_KANAN_MIN   20
#define SERVO_KANAN_MAX   45
#define SERVO_DEPAN_MIN   80
#define SERVO_DEPAN_MAX   100
#define SERVO_KIRI_MIN    135
#define SERVO_KIRI_MAX    160
#define SERVO_TENGAH      90

#define SERVO_STEP         5    // langkah per gerakan (derajat)
#define SERVO_DELAY       50    // jeda antar langkah (ms)

// === Relay ===
// Modul relay umumnya active-low: LOW = ON, HIGH = OFF
#define RELAY_ON   LOW
#define RELAY_OFF  HIGH

// Delay OFF relay (ms) supaya pompa tidak cepat mati-nyala
#define RELAY_OFF_DELAY  2000

Servo myServo;
int posServo = SERVO_TENGAH;
int arahSapu = 1;

bool relayAktif = false;
unsigned long waktuApiTerakhir = 0;

void setup() {
  Serial.begin(9600);

  myServo.attach(SERVO_PIN);
  myServo.write(SERVO_TENGAH);

  pinMode(FLAME_LEFT_PIN, INPUT);
  pinMode(FLAME_FRONT_PIN, INPUT);
  pinMode(FLAME_RIGHT_PIN, INPUT);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF);  // pastikan relay mati saat mulai

  Serial.println("=== FLAME + SERVO + RELAY READY ===");
}

void loop() {
  int flameLeft  = analogRead(FLAME_LEFT_PIN);
  int flameFront = analogRead(FLAME_FRONT_PIN);
  int flameRight = analogRead(FLAME_RIGHT_PIN);

  Serial.print("Left: ");
  Serial.print(flameLeft);
  Serial.print(" | Front: ");
  Serial.print(flameFront);
  Serial.print(" | Right: ");
  Serial.println(flameRight);

  bool adaApiKiri  = (flameLeft  < API_JAUH_THRESHOLD);
  bool adaApiDepan = (flameFront < API_JAUH_THRESHOLD);
  bool adaApiKanan = (flameRight < API_JAUH_THRESHOLD);

  bool adaApi = adaApiKiri || adaApiDepan || adaApiKanan;

  // ==========================
  // LOGIKA RELAY
  // ==========================
  if (adaApi) {
    waktuApiTerakhir = millis();       // catat waktu terakhir api terlihat
    if (!relayAktif) {
      digitalWrite(RELAY_PIN, RELAY_ON);
      relayAktif = true;
      Serial.println("RELAY: ON (pompa nyala)");
    }
  } else {
    // Tidak ada api -> cek apakah sudah lewat delay OFF
    if (relayAktif && (millis() - waktuApiTerakhir >= RELAY_OFF_DELAY)) {
      digitalWrite(RELAY_PIN, RELAY_OFF);
      relayAktif = false;
      Serial.println("RELAY: OFF (pompa mati)");
    }
  }

  // ==========================
  // LOGIKA SERVO
  // ==========================
  if (!adaApi) {
    // Tidak ada api -> kembali ke tengah
    if (posServo != SERVO_TENGAH) {
      myServo.write(SERVO_TENGAH);
      posServo = SERVO_TENGAH;
      Serial.println("Tidak ada api -> SERVO TENGAH (90)");
    }
    delay(200);
    return;
  }

  if (adaApiKanan && !adaApiKiri) {
    sapuRentang(SERVO_KANAN_MIN, SERVO_KANAN_MAX);
    Serial.println("Api di KANAN -> sapu 20-45");
    return;
  }

  if (adaApiKiri && !adaApiKanan) {
    sapuRentang(SERVO_KIRI_MIN, SERVO_KIRI_MAX);
    Serial.println("Api di KIRI -> sapu 135-160");
    return;
  }

  if (adaApiDepan) {
    sapuRentang(SERVO_DEPAN_MIN, SERVO_DEPAN_MAX);
    Serial.println("Api di DEPAN -> sapu 80-100");
    return;
  }

  // Api di kiri & kanan sekaligus -> tetap tengah
  if (posServo != SERVO_TENGAH) {
    myServo.write(SERVO_TENGAH);
    posServo = SERVO_TENGAH;
  }
  Serial.println("Api di KIRI & KANAN -> SERVO TENGAH (90)");
  delay(200);
}

// Fungsi sapuan bolak-balik dalam rentang [min, max]
void sapuRentang(int minAngle, int maxAngle) {
  posServo += arahSapu * SERVO_STEP;

  if (posServo >= maxAngle) {
    posServo = maxAngle;
    arahSapu = -1;
  } else if (posServo <= minAngle) {
    posServo = minAngle;
    arahSapu = 1;
  }

  myServo.write(posServo);
  delay(SERVO_DELAY);
}
