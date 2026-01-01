#include <Servo.h>  
#include <LiquidCrystal.h>
#include <Wire.h>
#include <RTClib.h>  // For external RTC (DS3231)

Servo servo; // create servo object

// Pin definitions
const int servoPin = 6;
const int buttonPin = 9;
const int ledPin = 7;
const int buzzerPin = 8;

// Servo variables
int angle = 0;
const int angleIncrement = 45;
int newAngle;
const int movementDelay = 50;

// LCD setup
const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 3, d7 = 2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

// RTC object
RTC_DS3231 rtc;

// Dispensing schedule - only 4:30 PM and 4:31 PM
const int numSchedules = 2;
int dispensingSchedule[numSchedules][2] = {
  {16, 30}, // 4:30 PM (16:30 in 24-hour format)
  {16, 31}  // 4:31 PM (16:31 in 24-hour format)
};

// Variables to prevent multiple triggers
int lastDispensedHour = -1;
int lastDispensedMinute = -1;

void setup() {
  pinMode(buttonPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  digitalWrite(buzzerPin, LOW);
  
  servo.attach(servoPin);
  servo.write(angle);
  Serial.begin(9600);

  // Initialize LCD
  lcd.begin(16, 2);
  lcd.print("Pill dispenser");
  lcd.setCursor(0, 1);
  lcd.print("ready!");
  delay(2000);
  lcd.clear();

  // Initialize RTC
  if (!rtc.begin()) {
    lcd.print("RTC Error!");
    while (1);
  }
  
  if (rtc.lostPower()) {
    Serial.println("RTC lost power, setting time...");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void loop() {
  DateTime now = rtc.now();
  updateLCD(now);
  
  // Check if it's time to dispense
  checkDispensingSchedule(now);
}

void checkDispensingSchedule(DateTime now) {
  // Only check once per second
  static int lastSecond = -1;
  if (now.second() == lastSecond) return;
  lastSecond = now.second();

  for (int i = 0; i < numSchedules; i++) {
    if (dispensingSchedule[i][0] == now.hour() && 
        dispensingSchedule[i][1] == now.minute() &&
        (now.hour() != lastDispensedHour || now.minute() != lastDispensedMinute)) {
      
      // Prevent multiple triggers for the same minute
      lastDispensedHour = now.hour();
      lastDispensedMinute = now.minute();
      
      char timeStr[6];
      sprintf(timeStr, "%02d:%02d", now.hour(), now.minute());
      dispensePill(timeStr);
    }
  }
}

void dispensePill(const char* timeStr) {
  // Show dispensing message
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Dispensing pill");
  lcd.setCursor(0, 1);
  lcd.print("Time: ");
  lcd.print(timeStr);
  
  // Sound alarm before moving servo
  activateAlarm();
  
  // Move servo
  newAngle = angle + angleIncrement;
  
  if (newAngle <= 180) {
    while(angle < newAngle) {
      angle = angle + 1;
      servo.write(angle);
      delay(movementDelay);
    }
  } else {
    while(angle > 0) {
      angle = angle - 1;
      servo.write(angle);
      delay(movementDelay);
    }
  }
  
  // Keep message on screen for 5 seconds
  delay(5000);
}

void activateAlarm() {
  // Flash LED and buzzer 3 times
  for (int i = 0; i < 3; i++) {
    digitalWrite(ledPin, HIGH);
    digitalWrite(buzzerPin, HIGH);
    delay(300);
    digitalWrite(ledPin, LOW);
    digitalWrite(buzzerPin, LOW);
    delay(300);
  }
}

void updateLCD(DateTime now) {
  // Display date (MM/DD/YYYY)
  lcd.setCursor(0, 0);
  if (now.month() < 10) lcd.print("0");
  lcd.print(now.month());
  lcd.print("/");
  if (now.day() < 10) lcd.print("0");
  lcd.print(now.day());
  lcd.print("/");
  lcd.print(now.year());

  // Display time (HH:MM:SS)
  lcd.setCursor(0, 1);
  if (now.hour() < 10) lcd.print("0");
  lcd.print(now.hour());
  lcd.print(":");
  if (now.minute() < 10) lcd.print("0");
  lcd.print(now.minute());
  lcd.print(":");
  if (now.second() < 10) lcd.print("0");
  lcd.print(now.second());
}