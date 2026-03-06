#include <Arduino.h>
#include <Servo.h>

// =====================
// Ultrasonic Pins
// =====================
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
#define SIDE_CLEAR_DISTANCE_CM 20
#define ULTRASONIC_TIMEOUT_US 30000

#define LEFT_MOTOR_SPEED 150
#define RIGHT_MOTOR_SPEED 140

#define LEFT_MOTOR_REVERSED 1
#define RIGHT_MOTOR_REVERSED 0

#define START_BOOST_PWM 255
#define START_BOOST_MS 120

#define SERVO_CENTER_ANGLE 90
#define SERVO_LEFT_ANGLE 150
#define SERVO_RIGHT_ANGLE 30
#define SERVO_SCAN_DELAY_MS 300

#define STOP_BEFORE_TURN_MS 180
#define TURN_DURATION_MS 450
#define TURN_AROUND_DURATION_MS 800
#define REVERSE_DURATION_MS 250
#define LOOP_DELAY_MS 80

int lastValidDistance = 100;
int leftPrevDirection = 0;
int rightPrevDirection = 0;

// =====================
// Function Prototypes
// =====================
int readDistanceRaw();
int readDistanceStable();
int readDistanceAtAngle(int angle);

void moveForward();
void moveBackward();
void stopMotors();
void turnRight();
void turnLeft();
void turnAround();

void setLeftMotor(int direction);
void setRightMotor(int direction);

void setup() {
  Serial.begin(9600);

  // Ultrasonic
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Servo
  scannerServo.attach(SERVO_PIN);
  scannerServo.write(SERVO_CENTER_ANGLE);

  // Motors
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
  // Keep servo centered during normal driving
  scannerServo.write(SERVO_CENTER_ANGLE);
  delay(80);

  int frontDistance = readDistanceStable();

  if (frontDistance < 0) {
    frontDistance = lastValidDistance;
  } else {
    lastValidDistance = frontDistance;
  }

  Serial.print("Front Distance: ");
  Serial.println(frontDistance);

  if (frontDistance > OBSTACLE_DISTANCE_CM) {
    moveForward();
  } else {
    // Obstacle detected
    stopMotors();
    delay(STOP_BEFORE_TURN_MS);

    // Reverse slightly to create turning space
    moveBackward();
    delay(REVERSE_DURATION_MS);
    stopMotors();
    delay(150);

    // Scan left and right
    int leftDistance = readDistanceAtAngle(SERVO_LEFT_ANGLE);
    int rightDistance = readDistanceAtAngle(SERVO_RIGHT_ANGLE);

    // Return servo to center
    scannerServo.write(SERVO_CENTER_ANGLE);
    delay(SERVO_SCAN_DELAY_MS);

    Serial.print("Left Distance: ");
    Serial.println(leftDistance);
    Serial.print("Right Distance: ");
    Serial.println(rightDistance);

    // Fallback if scan fails
    if (leftDistance < 0) leftDistance = 0;
    if (rightDistance < 0) rightDistance = 0;

    // Decide direction
    if (leftDistance > rightDistance && leftDistance > SIDE_CLEAR_DISTANCE_CM) {
      Serial.println("Decision: TURN LEFT");
      turnLeft();
      delay(TURN_DURATION_MS);
    } 
    else if (rightDistance > leftDistance && rightDistance > SIDE_CLEAR_DISTANCE_CM) {
      Serial.println("Decision: TURN RIGHT");
      turnRight();
      delay(TURN_DURATION_MS);
    } 
    else if (leftDistance > SIDE_CLEAR_DISTANCE_CM) {
      Serial.println("Decision: TURN LEFT (minimum clear)");
      turnLeft();
      delay(TURN_DURATION_MS);
    } 
    else if (rightDistance > SIDE_CLEAR_DISTANCE_CM) {
      Serial.println("Decision: TURN RIGHT (minimum clear)");
      turnRight();
      delay(TURN_DURATION_MS);
    } 
    else {
      // Both sides blocked
      Serial.println("Decision: TURN AROUND");
      moveBackward();
      delay(REVERSE_DURATION_MS + 150);
      stopMotors();
      delay(100);

      turnAround();
      delay(TURN_AROUND_DURATION_MS);
    }

    stopMotors();
  }

  delay(LOOP_DELAY_MS);
}

// =====================
// Ultrasonic Functions
// =====================
int readDistanceRaw() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(5);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, ULTRASONIC_TIMEOUT_US);

  if (duration == 0) {
    Serial.println("Sensor Error: No Echo");
    return -1;
  }

  int cm = duration * 0.034 / 2;
  return cm;
}

int readDistanceStable() {
  const int samples = 3;
  int validCount = 0;
  int total = 0;

  for (int i = 0; i < samples; i++) {
    int d = readDistanceRaw();
    if (d > 0) {
      total += d;
      validCount++;
    }
    delay(25);
  }

  if (validCount == 0) {
    return -1;
  }

  return total / validCount;
}

int readDistanceAtAngle(int angle) {
  scannerServo.write(angle);
  delay(SERVO_SCAN_DELAY_MS);

  int d = readDistanceStable();

  Serial.print("Angle ");
  Serial.print(angle);
  Serial.print(" => ");
  Serial.println(d);

  return d;
}

// =====================
// Motor Functions
// =====================
void moveForward() {
  setLeftMotor(1);
  setRightMotor(1);
}

void moveBackward() {
  setLeftMotor(-1);
  setRightMotor(-1);
}

void stopMotors() {
  setLeftMotor(0);
  setRightMotor(0);
}

void turnRight() {
  setLeftMotor(1);
  setRightMotor(-1);
}

void turnLeft() {
  setLeftMotor(-1);
  setRightMotor(1);
}

void turnAround() {
  // Simple in-place turn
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
    if (leftPrevDirection == 0) {
      analogWrite(ENA, START_BOOST_PWM);
      delay(START_BOOST_MS);
    }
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