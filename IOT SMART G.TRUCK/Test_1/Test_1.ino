/*
 * Simple Dual Sensor Test: HC-SR04 & IR Obstacle Sensor
 * HC-SR04: Trig -> Pin 2, Echo -> Pin 3
 * IR Sensor: OUT -> Pin 11
 */

const int TRIG_PIN = 2;
const int ECHO_PIN = 3;
const int IR_PIN   = 11;

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IR_PIN, INPUT);

  Serial.println("========================================");
  Serial.println("     DUAL SENSOR REAL-TIME MONITOR      ");
  Serial.println("========================================");
  delay(1000);
}

void loop() {
  // 1. Measure distance with HC-SR04
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout (~5m max)
  float distanceCm = (duration > 0) ? (duration * 0.0343) / 2.0 : -1.0;

  // 2. Read IR sensor (active-LOW: LOW = object detected)
  int irState = digitalRead(IR_PIN);

  // 3. Print readings side-by-side
  Serial.print("Distance: ");
  if (distanceCm < 0) {
    Serial.print("Out of Range   |   ");
  } else {
    Serial.print(distanceCm, 1);
    Serial.print(" cm        |   ");
  }

  Serial.print("IR Sensor: ");
  if (irState == LOW) {
    Serial.println("[ OBJECT DETECTED ]");
  } else {
    Serial.println("[ CLEAR ]");
  }

  delay(250); // Updates 4 times per second
}