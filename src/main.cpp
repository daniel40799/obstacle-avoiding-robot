#include <Arduino.h>
#include <Servo.h>

// =====================
// Ultrasonic Pins
// =====================
// #define TRIG_PIN A5
// #define ECHO_PIN A4

#define TRIG_PIN 10
#define ECHO_PIN 12

// =====================
// Servo
// =====================
#define SERVO_PIN 3
Servo scannerServo;

// =====================
// Motor Driver Pins (L298N)
// =====================
#define ENA 5 
#define IN1 7
#define IN2 8 
#define IN3 9
#define IN4 11
#define ENB 6

// =====================
// Settings
// =====================
#define OBSTACLE_DISTANCE_CM 25
#define ULTRASONIC_TIMEOUT_US 30000
#define LEFT_MOTOR_SPEED 150
#define RIGHT_MOTOR_SPEED 140
#define LEFT_MOTOR_REVERSED 1
#define RIGHT_MOTOR_REVERSED 0
#define START_BOOST_PWM 255
#define START_BOOST_MS 120
#define SERVO_SCAN_DELAY_MS 200
#define TURN_DURATION_MS 450
#define STOP_BEFORE_TURN_MS 180

long duration;
int distance;
int lastValidDistance = 100;
int leftPrevDirection = 0;
int rightPrevDirection = 0;

// =====================
// Function Prototypes
// =====================
int readDistance();
void moveForward();
void stopMotors();
void turnRight();
void setLeftMotor(int direction);
void setRightMotor(int direction);

void setup() {

  Serial.begin(9600);

  // =====================
  // Ultrasonic
  // =====================
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // =====================
  // Servo Setup
  // =====================
  scannerServo.attach(SERVO_PIN);
  scannerServo.write(90);  // Center servo

  // =====================
  // Motor Pins
  // =====================
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENB, OUTPUT);

  stopMotors();
  delay(500);

  Serial.println("Robot Ready...");
}

void loop() {

  // ===== Servo Scan Test =====
  scannerServo.write(45);
  delay(SERVO_SCAN_DELAY_MS);
  scannerServo.write(90);
  delay(SERVO_SCAN_DELAY_MS);
  scannerServo.write(135);
  delay(SERVO_SCAN_DELAY_MS);
  scannerServo.write(90);

  // ===== Sensor Read =====
  distance = readDistance();

  Serial.print("Distance: ");
  Serial.println(distance);

    if (distance < 0) {
    distance = lastValidDistance;
  } else {
    lastValidDistance = distance;
  }

  if (distance > OBSTACLE_DISTANCE_CM) {
    moveForward();
  } 
  else {
    stopMotors();
    delay(STOP_BEFORE_TURN_MS);
    turnRight();
    delay(TURN_DURATION_MS);
    stopMotors();
  }

  delay(100);
}

// =====================
// Ultrasonic Function
// =====================
int readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durationLocal = pulseIn(ECHO_PIN, HIGH, 40000);

  if (durationLocal == 0) {
    Serial.println("Sensor Error: No Echo");
    return -1;
  }

  int cm = durationLocal * 0.034 / 2;
  return cm;
}

// =====================
// Motor Functions
// =====================
void moveForward() {
  setLeftMotor(1);
  setRightMotor(1);
}

void stopMotors() {
  setLeftMotor(0);
  setRightMotor(0);
}

void turnRight() {
  setLeftMotor(1);
  setRightMotor(-1);
}

void setLeftMotor(int direction) {

  int actualDirection = LEFT_MOTOR_REVERSED ? -direction : direction;

  if (actualDirection > 0) {
    if (leftPrevDirection == 0) {
      analogWrite(ENA, START_BOOST_PWM);
      delay(START_BOOST_MS);
    }
    analogWrite(ENA, LEFT_MOTOR_SPEED);
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } 
  else if (actualDirection < 0) {
    analogWrite(ENA, LEFT_MOTOR_SPEED);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
  } 
  else {
    analogWrite(ENA, 0);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }

  leftPrevDirection = actualDirection;
}

void setRightMotor(int direction) {

  int actualDirection = RIGHT_MOTOR_REVERSED ? -direction : direction;

  if (actualDirection > 0) {
    if (rightPrevDirection == 0) {
      analogWrite(ENB, START_BOOST_PWM);
      delay(START_BOOST_MS);
    }
    analogWrite(ENB, RIGHT_MOTOR_SPEED);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } 
  else if (actualDirection < 0) {
    if (rightPrevDirection == 0) {
      analogWrite(ENB, START_BOOST_PWM);
      delay(START_BOOST_MS);
    }
    analogWrite(ENB, RIGHT_MOTOR_SPEED);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } 
  else {
    analogWrite(ENB, 0);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
  }

  rightPrevDirection = actualDirection;
}