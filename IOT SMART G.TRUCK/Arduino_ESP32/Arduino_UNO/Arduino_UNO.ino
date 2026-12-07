#include <Servo.h>

const int TRIG_PIN  = 2;
const int ECHO_PIN  = 3;
const int IN1       = 4;
const int ENA       = 5;
const int ENB       = 6;
const int IN2       = 7;
const int IN3       = 8;
const int IN4       = 9;
const int SERVO_PIN = 10;
const int IR_PIN    = 11;

const int SCOOP_GROUND_POS = 15;
const int SCOOP_DUMP_POS   = 145;

const int CRUISE_SPEED = 130;
const int TURN_SPEED   = 175;

Servo scoopServo;
bool isAutonomous = false;

int currentLeftSpeed  = 0;
int currentRightSpeed = 0;

unsigned long lastCommandTime = 0;
const unsigned long FAILSAFE_TIMEOUT = 1500;

void applyDirection(int leftTarget, int rightTarget) {
  if (leftTarget > 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else if (leftTarget < 0) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }

  if (rightTarget > 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (rightTarget < 0) {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }
}

void setMotorsRamped(int targetLeft, int targetRight) {
  applyDirection(targetLeft, targetRight);

  int absTargetLeft  = abs(targetLeft);
  int absTargetRight = abs(targetRight);

  while (currentLeftSpeed != absTargetLeft || currentRightSpeed != absTargetRight) {
    if (currentLeftSpeed < absTargetLeft)  currentLeftSpeed = min(currentLeftSpeed + 25, absTargetLeft);
    else if (currentLeftSpeed > absTargetLeft) currentLeftSpeed = max(currentLeftSpeed - 25, absTargetLeft);

    if (currentRightSpeed < absTargetRight) currentRightSpeed = min(currentRightSpeed + 25, absTargetRight);
    else if (currentRightSpeed > absTargetRight) currentRightSpeed = max(currentRightSpeed - 25, absTargetRight);

    analogWrite(ENA, currentLeftSpeed);
    analogWrite(ENB, currentRightSpeed);
    delay(12);
  }
}

void stopRobot() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  currentLeftSpeed  = 0;
  currentRightSpeed = 0;
}

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 25000);
  if (duration == 0) return 999.0;
  return (duration * 0.0343) / 2.0;
}

void runScoop() {
  stopRobot();
  delay(150);

  for (int pos = SCOOP_GROUND_POS; pos <= SCOOP_DUMP_POS; pos += 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(600);

  for (int pos = SCOOP_DUMP_POS; pos >= SCOOP_GROUND_POS; pos -= 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(200);
}

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IR_PIN, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  scoopServo.attach(SERVO_PIN);
  scoopServo.write(SCOOP_GROUND_POS);
  stopRobot();
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    lastCommandTime = millis();

    if (cmd == 'A') {
      isAutonomous = true;
      stopRobot();
    } else if (cmd == 'M') {
      isAutonomous = false;
      stopRobot();
    }

    if (!isAutonomous) {
      if (cmd == 'F') setMotorsRamped(CRUISE_SPEED, CRUISE_SPEED);
      else if (cmd == 'B') setMotorsRamped(-CRUISE_SPEED, -CRUISE_SPEED);
      else if (cmd == 'L') setMotorsRamped(-TURN_SPEED, TURN_SPEED);
      else if (cmd == 'R') setMotorsRamped(TURN_SPEED, -TURN_SPEED);
      else if (cmd == 'S') stopRobot();
      else if (cmd == 'K') runScoop();
    }
  }

  if (digitalRead(IR_PIN) == LOW) {
    runScoop();
    lastCommandTime = millis();
    return;
  }

  float dist = readDistance();
  if (dist < 20.0) {
    stopRobot();
    if (isAutonomous) {
      delay(150);
      setMotorsRamped(-CRUISE_SPEED, -CRUISE_SPEED);
      delay(350);
      setMotorsRamped(TURN_SPEED, -TURN_SPEED);
      delay(400);
      stopRobot();
      delay(150);
      return;
    }
    return;
  }

  if (!isAutonomous && (millis() - lastCommandTime > FAILSAFE_TIMEOUT)) {
    stopRobot();
  }

  if (isAutonomous) {
    setMotorsRamped(CRUISE_SPEED, CRUISE_SPEED);
    delay(30);
  }
}