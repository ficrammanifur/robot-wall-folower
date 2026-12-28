#define SPEED 200

// Motor kanan
#define MOTOR_ENA 10
#define MOTOR_IN1 8
#define MOTOR_IN2 9

// Motor kiri
#define MOTOR_ENB 5
#define MOTOR_IN3 6
#define MOTOR_IN4 7

void setup() {
  Serial.begin(9600);

  pinMode(MOTOR_ENA, OUTPUT);
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(MOTOR_ENB, OUTPUT);
  pinMode(MOTOR_IN3, OUTPUT);
  pinMode(MOTOR_IN4, OUTPUT);

  stopMotors();

  Serial.println("==========================");
  Serial.println(" ROBOT MOTOR CONTROLLER");
  Serial.println("==========================");
  Serial.println("W = MAJU");
  Serial.println("S = MUNDUR");
  Serial.println("A = BELOK KIRI");
  Serial.println("D = BELOK KANAN");
  Serial.println("X = STOP");
  Serial.println("==========================");
}

// ==========================
// MOTOR KANAN
// ==========================
void kananMaju() {
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);
  analogWrite(MOTOR_ENA, SPEED);
}

void kananMundur() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, HIGH);
  analogWrite(MOTOR_ENA, SPEED);
}

// ==========================
// MOTOR KIRI
// ==========================
void kiriMaju() {
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, HIGH);
  analogWrite(MOTOR_ENB, SPEED);
}

void kiriMundur() {
  digitalWrite(MOTOR_IN3, HIGH);
  digitalWrite(MOTOR_IN4, LOW);
  analogWrite(MOTOR_ENB, SPEED);
}

// ==========================
// GERAK ROBOT
// ==========================
void maju() {
  kananMaju();
  kiriMaju();
  Serial.println("MAJU");
}

void mundur() {
  kananMundur();
  kiriMundur();
  Serial.println("MUNDUR");
}

// DIPERBAIKI: belok kiri = kanan maju, kiri mundur
void belokKiri() {
  kananMaju();
  kiriMundur();
  Serial.println("BELOK KIRI");
}

// DIPERBAIKI: belok kanan = kanan mundur, kiri maju
void belokKanan() {
  kananMundur();
  kiriMaju();
  Serial.println("BELOK KANAN");
}

void stopMotors() {
  analogWrite(MOTOR_ENA, 0);
  analogWrite(MOTOR_ENB, 0);
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, LOW);
  Serial.println("STOP");
}

// ==========================
// SERIAL CONTROL
// ==========================
void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    if (cmd == '\n' || cmd == '\r') {
      return;
    }

    switch (cmd) {
      case 'w':
      case 'W':
        maju();
        break;

      case 's':
      case 'S':
        mundur();
        break;

      case 'a':
      case 'A':
        belokKiri();
        break;

      case 'd':
      case 'D':
        belokKanan();
        break;

      case 'x':
      case 'X':
        stopMotors();
        break;

      default:
        Serial.println("Perintah tidak valid!");
        break;
    }
  }
}
