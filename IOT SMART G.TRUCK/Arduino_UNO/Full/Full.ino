// DOCUMENTATION
/*
 * Smart Autonomous Garbage Collector Robot
 * Core Behavior:
 *   - Moves forward searching for trash
 *   - Ultrasonic < 20cm -> Reverses & turns to avoid walls
 *   - IR Sensor LOW     -> Stops & operates servo scoop into onboard bin
 */

#include <Servo.h>

// Ultrasonic Sensor Pins
const int TRIG_PIN = 2;
const int ECHO_PIN = 3;

// L298N Motor Driver Pins
const int ENA = 5;
const int IN1 = 4;
const int IN2 = 7;
const int IN3 = 8;
const int IN4 = 9;
const int ENB = 6;

// Actuator & Sensor Pins
const int SERVO_PIN = 10;
const int IR_PIN    = 11;

// Calibrated Scoop Angles
const int SCOOP_GROUND_POS = 15;   // Resting/patrolling close to surface
const int SCOOP_DUMP_POS   = 145;  // Raised angle to tilt waste into the bin

// Speed settings (0 - 255)
const int CRUISE_SPEED = 160;
const int TURN_SPEED   = 175;

Servo scoopServo;

void setup() {
  Serial.begin(9600);

  // Sensor Pin Configurations
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IR_PIN, INPUT);

  // Motor Driver Configurations
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Servo Setup
  scoopServo.attach(SERVO_PIN);
  scoopServo.write(SCOOP_GROUND_POS);

  delay(1500); // Wait for sensors to settle
  Serial.println("System Initialized: Autonomous Garbage Collection Mode Active.");
}

// Drive Engine Helper
void drive(int leftSpeed, int rightSpeed) {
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

void stopRobot() {
  drive(0, 0);
}

// Ultrasonic Distance Reader
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return 999.0; // Clear path / timeout
  return (duration * 0.0343) / 2.0;
}

// Smooth Scoop Cycle
void collectGarbage() {
  Serial.println("[EVENT] Waste detected! Initiating collection cycle.");
  stopRobot();
  delay(300);

  // Creep forward slightly to secure item in scoop bed
  drive(120, 120);
  delay(250);
  stopRobot();
  delay(200);

  // Lift scoop steadily to avoid flinging light paper
  for (int pos = SCOOP_GROUND_POS; pos <= SCOOP_DUMP_POS; pos += 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(600); // Hold over bin to ensure item clears scoop

  // Return to ground level
  for (int pos = SCOOP_DUMP_POS; pos >= SCOOP_GROUND_POS; pos -= 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(300);
  Serial.println("[EVENT] Collection complete. Resuming patrol.");
}

// Obstacle Avoidance Maneuver
void avoidObstacle() {
  Serial.println("[NAV] Obstacle ahead. Avoiding.");
  stopRobot();
  delay(200);

  // Reverse briefly
  drive(-CRUISE_SPEED, -CRUISE_SPEED);
  delay(400);

  // Pivot right
  drive(TURN_SPEED, -TURN_SPEED);
  delay(450);

  stopRobot();
  delay(150);
}

void loop() {
  //This block checks for waste directly in the scoop area
  int irReading = digitalRead(IR_PIN);
  if (irReading == LOW) {
    collectGarbage();
    return;
  }

  // Check for wall/furniture obstacles ahead
  float frontDistance = getDistance();
  if (frontDistance < 20.0) {
    avoidObstacle();
    return;
  }

  // if Clear path -> then Standard Forward Patrol
  drive(CRUISE_SPEED, CRUISE_SPEED);
  delay(50);
}