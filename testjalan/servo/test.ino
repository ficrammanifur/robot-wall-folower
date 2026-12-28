#include <Servo.h>

#define SERVO_PIN 3

Servo myServo;

void setup() {
  Serial.begin(9600);

  myServo.attach(SERVO_PIN);

  Serial.println("=== SERVO 3 POSITION TEST ===");
}

void loop() {

  // KIRI
  myServo.write(135);
  Serial.println("POSISI: KIRI (135)");
  delay(1500);

  // TENGAH
  myServo.write(90);
  Serial.println("POSISI: TENGAH (90)");
  delay(1500);

  // KANAN
  myServo.write(40);
  Serial.println("POSISI: KANAN (40)");
  delay(1500);

}
