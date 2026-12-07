/*
 * Diagnostic Test: 4 BO Motors (L298N) + MG90S Servo
 * Elevation check: Prop the chassis up so wheels can spin freely.
 */

#include <Servo.h>

// Motor Driver Pins
const int ENA = 5;
const int IN1 = 4;
const int IN2 = 7;
const int IN3 = 8;
const int IN4 = 9;
const int ENB = 6;

// Servo
const int SERVO_PIN = 10;
Servo scoopServo;

void setup() {
  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  scoopServo.attach(SERVO_PIN);
  scoopServo.write(15); // Rest position near ground

  Serial.println("========================================");
  Serial.println("   DRIVE & SERVO HARDWARE TEST ACTIVE   ");
  Serial.println("========================================");
  delay(2000);
}

void setMotors(int leftSpeed, int rightSpeed) {
  // Left side direction
  if (leftSpeed > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (leftSpeed < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    leftSpeed = -leftSpeed;
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }

  // Right side direction
  if (rightSpeed > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (rightSpeed < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    rightSpeed = -rightSpeed;
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }

  analogWrite(ENA, constrain(leftSpeed, 0, 255));
  analogWrite(ENB, constrain(rightSpeed, 0, 255));
}

void loop() {
  // 1. Move Forward (PWM = 180)
  Serial.println("Action: FORWARD");
  setMotors(180, 180);
  delay(2000);

  // 2. Stop
  Serial.println("Action: STOP");
  setMotors(0, 0);
  delay(1000);

  // 3. Move Backward
  Serial.println("Action: REVERSE");
  setMotors(-180, -180);
  delay(2000);

  // 4. Stop
  setMotors(0, 0);
  delay(1000);

  // 5. Test Servo Scoop Cycle
  Serial.println("Action: SERVO SCOOPING UP");
  for (int pos = 15; pos <= 140; pos += 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(800);

  Serial.println("Action: SERVO RETURNING TO GROUND");
  for (int pos = 140; pos >= 15; pos -= 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(2000);
}