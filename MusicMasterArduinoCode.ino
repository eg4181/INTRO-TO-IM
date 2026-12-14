#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_L3GD20_U.h>

Adafruit_L3GD20_Unified gyro = Adafruit_L3GD20_Unified(20);

// Button switch pins (inside prongs)
int btnPin1 = 2;
int btnPin2 = 3;
int btnPin3 = 4;
int btnPin4 = 5;

// Button LED pins (outside prongs)
int ledPin1 = 8;
int ledPin2 = 9;
int ledPin3 = 10;
int ledPin4 = 11;

const float NOISE_DEADZONE = 0.26;
const float ANGLE_THRESHOLD = 0.61;
const unsigned long COOLDOWN_MS = 1000;

float accumulatedAngle = 0.0;
unsigned long lastReadTime = 0;
unsigned long lastTriggerTime = 0;
bool sensorReady = false;

void setup() {
  Serial.begin(9600);

  pinMode(btnPin1, INPUT_PULLUP);
  pinMode(btnPin2, INPUT_PULLUP);
  pinMode(btnPin3, INPUT_PULLUP);
  pinMode(btnPin4, INPUT_PULLUP);

  pinMode(ledPin1, OUTPUT);
  pinMode(ledPin2, OUTPUT);
  pinMode(ledPin3, OUTPUT);
  pinMode(ledPin4, OUTPUT);

  if (gyro.begin(GYRO_RANGE_250DPS)) {
    sensorReady = true;
  } else if (gyro.begin(GYRO_RANGE_250DPS, 0x69)) {
    sensorReady = true;
  }

  lastReadTime = millis();
}

void loop() {
  unsigned long now = millis();
  float dt = (now - lastReadTime) / 1000.0;
  lastReadTime = now;

  // 1. Check Gyro for Overdrive
  int overdrive = 0;
  if (sensorReady) {
    sensors_event_t event;
    gyro.getEvent(&event);

    float totalSpeed = sqrt(
      event.gyro.x * event.gyro.x +
      event.gyro.y * event.gyro.y +
      event.gyro.z * event.gyro.z
    );

    if (totalSpeed > NOISE_DEADZONE) {
      accumulatedAngle += totalSpeed * dt;
    } else {
      accumulatedAngle = max(0.0f, accumulatedAngle - (2.1f * dt));
    }

    if (accumulatedAngle >= ANGLE_THRESHOLD && (now - lastTriggerTime > COOLDOWN_MS)) {
      overdrive = 1;
      accumulatedAngle = 0.0;
      lastTriggerTime = now;
    }
  }

  // 2. Read buttons (1 when pressed, 0 when not pressed)
  int b1 = (digitalRead(btnPin1) == LOW) ? 1 : 0;
  int b2 = (digitalRead(btnPin2) == LOW) ? 1 : 0;
  int b3 = (digitalRead(btnPin3) == LOW) ? 1 : 0;
  int b4 = (digitalRead(btnPin4) == LOW) ? 1 : 0;

  // 3. Turn each button's LED on ONLY while pressed
  digitalWrite(ledPin1, b1);
  digitalWrite(ledPin2, b2);
  digitalWrite(ledPin3, b3);
  digitalWrite(ledPin4, b4);

  // 4. Send 5 plain numbers: overdrive,b1,b2,b3,b4
  Serial.print(overdrive);
  Serial.print(",");
  Serial.print(b1);
  Serial.print(",");
  Serial.print(b2);
  Serial.print(",");
  Serial.print(b3);
  Serial.print(",");
  Serial.println(b4);

if (Serial.available() > 0) {
    Serial.readStringUntil('\n');
  }
  delay(20);
}