#define BLYNK_TEMPLATE_ID "TMPL6CAHLgbIw"
#define BLYNK_TEMPLATE_NAME "FYP"
#define BLYNK_AUTH_TOKEN "0fq2pt9_loiX61gVVe5Rfl0almbyR7y1"

#define BLYNK_PRINT Serial
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

// WiFi credentials
char ssid[] = "AB";
char pass[] = "basit888";

// Relay (Motor)
int relayPin = D4;
#define VPIN_RELAY V3  // Blynk Button

// Ultrasonic sensor pins
#define TRIG_PIN D5
#define ECHO_PIN D6
#define VPIN_PERCENT V4  // Gauge widget

// Water level sensor pin
#define WATER_SENSOR_PIN D7  // digital output pin of water level sensor

// LDR sensor pin
#define LDR_PIN A0  // Analog input pin for LDR
#define LDR_THRESHOLD 1000  // Bright light threshold value

// Range (cm)
#define MIN_DISTANCE 8.0   // 100%
#define MAX_DISTANCE 15.0  // 0%

// Variables
bool motorState = false;  // false = OFF, true = ON
bool lightAlertSent = false; // To avoid repeating notifications

void setup() {
  Serial.begin(115200);

  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, HIGH); // Relay OFF initially (active LOW)

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(WATER_SENSOR_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Connecting to Blynk...");
}

// Function to measure distance
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10); 
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 10000);
  float distance = duration * 0.034 / 2.0;
  return distance;
}

// Calculate inverted percentage
float getPercent(float distance) {
  if (distance < MIN_DISTANCE) distance = MIN_DISTANCE;
  if (distance > MAX_DISTANCE) distance = MAX_DISTANCE;

  float percent = ((MAX_DISTANCE - distance) / (MAX_DISTANCE - MIN_DISTANCE)) * 100.0;
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;

  return percent;
}

// Blynk manual relay control
BLYNK_WRITE(VPIN_RELAY) {
  int btnState = param.asInt();
  motorState = (btnState == 1);
  digitalWrite(relayPin, motorState ? LOW : HIGH);
  Blynk.virtualWrite(VPIN_RELAY, motorState ? 1 : 0); // Sync button state
  Serial.print("Manual Control → Motor: ");
  Serial.println(motorState ? "ON" : "OFF");
}

// Automatic motor control logic
void autoMotorControl(float percent, int waterDetected) {
  // 3️⃣ NEW CONDITION: If motor ON but water not detected → Turn OFF immediately
  if (motorState && waterDetected == LOW) {
    delay(5000);
    motorState = false;
    Blynk.virtualWrite(VPIN_RELAY, motorState ? 1 : 0); // Sync button state
    Serial.println("⚠️ Water not detected → Motor turned OFF immediately!");
  }
  // 1️⃣ Motor ON & water detected & percent < 100 → stay ON
  else if (motorState && waterDetected == HIGH && percent < 100.0) {
    motorState = true; // keep ON
  
  }
  // 2️⃣ Motor ON & water detected & percent == 100 → turn OFF
  else if (motorState && waterDetected == HIGH && percent >= 100.0) {
    motorState = false;
     Blynk.virtualWrite(VPIN_RELAY, motorState ? 1 : 0); // Sync button state
  }
  // 4️⃣ Motor OFF → remain OFF (default)
  else if (!motorState) {
    motorState = false;

  }

  // Apply motor state to relay
  digitalWrite(relayPin, motorState ? LOW : HIGH);
}

// LDR light detection + notification
void checkLightSensor() {
  int ldrValue = analogRead(LDR_PIN);
  Serial.print("LDR Value: ");
  Serial.println(ldrValue);

  if (ldrValue > LDR_THRESHOLD && !lightAlertSent) {
    Blynk.logEvent("bright_light", "FIRE AND SMOKE detected! ☀️");
    lightAlertSent = true;
    Serial.println("📲 Notification Sent: FIRE AND SMOKE detected!");

        // If motor is ON, turn it OFF
    if (motorState == true) {
      motorState = false;
      digitalWrite(relayPin, HIGH);  // relay OFF
      Blynk.virtualWrite(VPIN_RELAY, 0); // update button
      Serial.println("🔥 Motor turned OFF due to FIRE/SMOKE alert");
    }
  } 

  
  else if (ldrValue <= LDR_THRESHOLD) {
    lightAlertSent = false; // reset when light goes down
  }
}

void loop() {
  Blynk.run();

  float distance = getDistance();
  float percent = getPercent(distance);
  int waterDetected = digitalRead(WATER_SENSOR_PIN);

  // Send data to Blynk
  Blynk.virtualWrite(VPIN_PERCENT, percent);

  // Auto motor control
  autoMotorControl(percent, waterDetected);

  // LDR check
  checkLightSensor();

  // Debug info
  Serial.print("Distance: ");
  Serial.print(distance, 2);
  Serial.print(" cm | Level: ");
  Serial.print(percent, 1);
  Serial.print("% | Water Sensor: ");
  Serial.print(waterDetected == HIGH ? "WATER" : "NO WATER");
  Serial.print(" | Motor: ");
  Serial.println(motorState ? "ON" : "OFF");

  delay(1000);
}

