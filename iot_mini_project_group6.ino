#include <Wire.h>
#include <ESP32Servo.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>

// กำหนดขาอุปกรณ์
#define SERVO_PIN 19

#define HAND_TRIG 5
#define HAND_ECHO 18

#define TRASH_TRIG 25
#define TRASH_ECHO 26

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// อุปกรณ์
Servo lidServo;
RTC_DS3231 rtc;

// ตั้งค่าฝาถัง
const int OPEN_ANGLE = 90;
const int CLOSE_ANGLE = 0;
const int CLOSE_DELAY = 3000;

// ระยะวัดระดับขยะ (เซนติเมตร)
const float EMPTY_DISTANCE = 30.0;
const float FULL_DISTANCE = 5.0;

unsigned long lastDetected = 0;
bool lidOpen = false;

// ฟังก์ชันวัดระยะ
float readDistance(int trigPin, int echoPin) {
digitalWrite(trigPin, LOW);
delayMicroseconds(2);

digitalWrite(trigPin, HIGH);
delayMicroseconds(10);
digitalWrite(trigPin, LOW);

long duration = pulseIn(echoPin, HIGH, 30000);

if (duration == 0) return -1;

return duration * 0.0343 / 2;
}

void setup() {
Serial.begin(115200);

pinMode(HAND_TRIG, OUTPUT);
pinMode(HAND_ECHO, INPUT);

pinMode(TRASH_TRIG, OUTPUT);
pinMode(TRASH_ECHO, INPUT);

// เริ่มต้น Servo
lidServo.attach(SERVO_PIN);
lidServo.write(CLOSE_ANGLE);

// เริ่มต้น I2C
Wire.begin(21, 22);

// เริ่มต้น OLED
if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
Serial.println("OLED Error");
while (true) delay(100);
}

// เริ่มต้น DS3231
if (!rtc.begin()) {
Serial.println("RTC Error");
while (true) delay(100);
}

if (rtc.lostPower()) {
rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}

display.clearDisplay();
display.setTextColor(SSD1306_WHITE);
display.setTextSize(1);
display.setCursor(0, 0);
display.println("Smart Trash Bin");
display.println("System Ready");
display.display();

delay(1500);
}

void loop() {
// ตรวจจับมือ
float handDistance = readDistance(HAND_TRIG, HAND_ECHO);
delay(50);

if (handDistance > 0 && handDistance < 15) {
lidServo.write(OPEN_ANGLE);
lidOpen = true;
lastDetected = millis();
}

// ปิดฝาหลังไม่มีมือ
if (lidOpen && millis() - lastDetected >= CLOSE_DELAY) {
lidServo.write(CLOSE_ANGLE);
lidOpen = false;
}

// วัดระดับขยะ
float trashDistance = readDistance(TRASH_TRIG, TRASH_ECHO);
int trashPercent = 0;

if (trashDistance > 0) {
trashPercent = (int)(
(EMPTY_DISTANCE - trashDistance) /
(EMPTY_DISTANCE - FULL_DISTANCE) * 100
);

trashPercent = constrain(trashPercent, 0, 100);
}

// อ่านเวลา
DateTime now = rtc.now();

// แสดงผล OLED
display.clearDisplay();
display.setCursor(0, 0);

display.println("SMART TRASH BIN");

display.print("Trash: ");
if (trashDistance > 0) {
display.print(trashPercent);
display.println("%");
} else {
display.println("No Reading");
}

display.print("Lid: ");
display.println(lidOpen ? "OPEN" : "CLOSED");

display.print("Time: ");
if (now.hour() < 10) display.print("0");
display.print(now.hour());
display.print(":");
if (now.minute() < 10) display.print("0");
display.print(now.minute());
display.print(":");
if (now.second() < 10) display.print("0");
display.println(now.second());

display.display();

delay(200);
}
