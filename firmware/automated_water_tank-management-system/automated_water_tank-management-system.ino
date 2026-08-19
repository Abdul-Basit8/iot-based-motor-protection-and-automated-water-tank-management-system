#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// LCD address (usually 0x27 or 0x3F — check yours)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin definitions
int flamePin = 2;     // Flame sensor connected to Digital pin 2
int buzzerPin = 8;    // Buzzer connected to Digital pin 8
int ledpin = 9;       // LED connected to Digital pin 9

// DHT sensor
#define DHTPIN A3     // DHT connected to analog pin A3
#define DHTTYPE DHT11 // DHT 11
DHT dht(DHTPIN, DHTTYPE);

// MQ-2 gas sensor
const int mq2Pin = A2;            // MQ-2 connected to analog pin A2
int mq2Threshold = 800;           // Adjust this threshold (0-1023) as needed
                                  // increase for less sensitivity, decrease for more

// Variables
int h; // humidity (approx)
int t; // temperature (approx)

void setup() {
  Serial.begin(9600);
  Serial.println("Temperature, Humidity, Flame & Gas Monitor");

  dht.begin();

  // Initialize the LCD
  lcd.begin();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(" Motor  Safety ");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);
  lcd.clear();

  pinMode(flamePin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledpin, OUTPUT);
}

void loop() {
  // Read DHT11 (takes ~250 ms)
  float fh = dht.readHumidity();
  float ft = dht.readTemperature();

  // handle possible read errors from DHT
  if (isnan(fh) || isnan(ft)) {
    Serial.println("DHT read failed");
    // keep previous values if desired, or set to -1 to indicate error
    h = -1;
    t = -100;
  } else {
    h = (int)fh;
    t = (int)ft;
  }

  // Print to serial
  Serial.print("Humidity: ");
  Serial.print(h);
  Serial.print(" %, Temp: ");
  Serial.print(t);
  Serial.println(" °C");

  // Read MQ-2
  int mq2Value = analogRead(mq2Pin);
  bool gasDetected = (mq2Value > mq2Threshold);
  Serial.print("MQ-2 Analog: ");
  Serial.println(mq2Value);

  // Read Flame sensor (original logic preserved)
  int flameValue = digitalRead(flamePin);
  Serial.print("Flame Sensor Value: ");
  Serial.println(flameValue);

  // Update LCD: show temp & humidity & gas value on second line
  lcd.setCursor(0, 0);
  lcd.print("Motor Safety      "); // pad to clear old text
  lcd.setCursor(0, 1);
  // show temperature and humidity
  if (h >= 0) {
    lcd.print("T:");
    lcd.print(t);
    lcd.print("C ");
    lcd.print("H:");
    lcd.print(h);
    lcd.print("%");
  } else {
    lcd.print("T:ERR H:ERR      ");
  }

  // Small delay so LCD is readable
  delay(800);

  // Alarm logic (kept original behavior but added MQ-2 cases)
  // Priority/order of messages:
  // 1) Flame + Temp (original)
  // 2) Flame + Gas
  // 3) Temp + Gas
  // 4) Flame only
  // 5) Temp only
  // 6) Gas only
  // 7) Normal

  if (flameValue == HIGH && t >= 40) {
    // Both flame and high temperature
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(ledpin, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Flame+Temp High!");
    lcd.setCursor(0, 1);
    lcd.print("Take Action!");
    Serial.println("ALERT: Flame + High Temp!");
  }
  else if (flameValue == HIGH && gasDetected) {
    // Flame + Gas
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(ledpin, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Flame + Gas Det!");
    lcd.setCursor(0, 1);
    lcd.print("Danger!");
    Serial.println("ALERT: Flame + Gas Detected!");
  }
  else if (gasDetected && t >= 40) {
    // Temp + Gas
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(ledpin, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Gas + Temp High!");
    lcd.setCursor(0, 1);
    lcd.print("Take Action!");
    Serial.println("ALERT: Gas + High Temp!");
  }
  else if (flameValue == HIGH && t < 40) {
    // Only flame detected (original)
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(ledpin, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Flame Detected!");
    lcd.setCursor(0, 1);
    lcd.print("Check Area");
    Serial.println("ALERT: Flame Detected!");
  }
  else if (flameValue == LOW && t >= 40) {
    // Only temperature high (original)
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(ledpin, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp Over 40C!");
    lcd.setCursor(0, 1);
    lcd.print("Check Motor");
    Serial.println("ALERT: Temperature High!");
  }
else if (gasDetected) {
    // Only gas detected (new)
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(ledpin, HIGH);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Gas Detected!");
    Serial.println("ALERT: Gas Detected!");
  }
  else {
    // Both normal → system normal (original)
    digitalWrite(buzzerPin, LOW);
    digitalWrite(ledpin, LOW);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("System Normal");
    
  }

  delay(3000);
}


