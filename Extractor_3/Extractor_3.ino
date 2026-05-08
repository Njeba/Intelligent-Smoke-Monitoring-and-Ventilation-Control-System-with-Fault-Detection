#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- PINS ----------------
const int gasA = A0;
const int buttonPin = 8;

const int red = 6;
const int green = 4;
const int blue = 5;
const int buzzer = 7;
const int pwmA = 9;      // standard PWM pin
const int tach1 = 2;   // fan tachometer signal (yellow wire)
const int tach2 = 3;    // Fan 2 tach signal

// --------------- ZONE NAME -------------
const char* zoneName = "ZONE A";

// --------------- STATES ----------------
#define OFF_STATE 0
#define LOW_STATE 1
#define MEDIUM_STATE 2
#define HIGH_STATE 3

#define AUTO_MODE 0
#define MANUAL_MODE 1

// --------------- VARIABLES -------------
int mode = AUTO_MODE;
int currentState = OFF_STATE;
int lastState = -1;

bool emergencyActive = false;
bool lastEmergency = false;
bool fan1Fault = false;
bool fan2Fault = false;

int manualLevel = 0;

int buttonState;
int lastButtonState = HIGH;

unsigned long pressStartTime = 0;
unsigned long offStartTime = 0;

int gasLevel = 0;

// Buzzer control
bool buzzerDisabled = false;
bool buzzerTempMuted = false;
unsigned long muteStartTime = 0;

// ---------- RPM measurement ----------
volatile unsigned int pulseCount1 = 0;
volatile unsigned int pulseCount2 = 0;
unsigned long lastRPMTime = 0;
int fan1RPM = 0;
int fan2RPM = 0;
int fanRPM =0;

// Check timers
unsigned long lastHealthCheck = 0;

// Thresholds per level
const int THRESH_LOW  = 800;
const int THRESH_MED  = 1000;
const int THRESH_HIGH = 1200;

// =======================================
// RPM interrupt
// =======================================
void countPulse1() { pulseCount1++; }
void countPulse2() { pulseCount2++; }

void calculateRPMs() {
  if (millis() - lastRPMTime >= 1000) {
    noInterrupts();
    unsigned int c1 = pulseCount1;
    unsigned int c2 = pulseCount2;
    pulseCount1 = 0;
    pulseCount2 = 0;
    interrupts();

    fan1RPM = (c1 / 2) * 60;
    fan2RPM = (c2 / 2) * 60;
    lastRPMTime = millis();

    Serial.print("F1: "); Serial.print(fan1RPM);
    Serial.print("  F2: "); Serial.println(fan2RPM);
    
  }
}

// =======================================
// SETUP
// =======================================
void setup() {
  Serial.begin(9600);

  pinMode(red, OUTPUT);
  pinMode(green, OUTPUT);
  pinMode(blue, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(pwmA, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(tach1, INPUT_PULLUP);   // use internal pull‑up
  pinMode(tach2, INPUT_PULLUP);   // use internal pull‑up

  attachInterrupt(digitalPinToInterrupt(tach1), countPulse1, FALLING);
  attachInterrupt(digitalPinToInterrupt(tach2), countPulse2, FALLING);

  lcd.init();
  lcd.backlight();
  lcd.clear();
}

// =======================================
// FAN HEALTH CHECK  (every 10 s)
// =======================================
void checkFanHealth() {
  if (millis() - lastHealthCheck < 10000) return;
  lastHealthCheck = millis();

  // reset fault indicators first
  fan1Fault = false;
  fan2Fault = false;

  int threshold = 0;
  switch (currentState) {
    case LOW_STATE:    threshold = THRESH_LOW;  break;
    case MEDIUM_STATE: threshold = THRESH_MED;  break;
    case HIGH_STATE:   threshold = THRESH_HIGH; break;
    default:           threshold = 0;           break;
  }

  if (threshold > 0) {
    if (fan1RPM < threshold) {
      Serial.println("Fan1A X");
      fan1Fault = true;
    }
    if (fan2RPM < threshold) {
      Serial.println("Fan2A X");
      fan2Fault = true;
    }
  }
}

// =======================================
// SAFETY MONITOR
// =======================================
void SafetyMonitor() {
  gasLevel = analogRead(gasA);
  // Add inside loop()
  static unsigned long lastGasPrint = 0;

 if (millis() - lastGasPrint >= 1000) {
    lastGasPrint = millis();
    Serial.print("Gas Sensor Value: ");
    Serial.println(gasLevel);   // uses existing gasValue variable
  }
  
  if (!emergencyActive && gasLevel > 150)
    emergencyActive = true;

  if (emergencyActive && gasLevel < 140)
    emergencyActive = false;
}

// =======================================
// BUTTON CONTROL
// =======================================
void ButtonControl() {
  buttonState = digitalRead(buttonPin);

  if (lastButtonState == HIGH && buttonState == LOW)
    pressStartTime = millis();

  if (lastButtonState == LOW && buttonState == HIGH) {
    unsigned long pressDuration = millis() - pressStartTime;

    if (pressDuration >= 5000) {
      buzzerDisabled = !buzzerDisabled;
    } 
    else if (pressDuration >= 1000) {
      buzzerTempMuted = true;
      muteStartTime = millis();
    } 
    else {
      mode = MANUAL_MODE;
      manualLevel++;
      if (manualLevel > 3)
        manualLevel = 0;
      currentState = manualLevel;
    }
  }

  lastButtonState = buttonState;
}

// =======================================
// AUTO CONTROL
// =======================================
void AutoControl() {
  const int HYST = 10;

  switch (currentState) {
    case OFF_STATE:
      if (gasLevel >= 105) currentState = LOW_STATE;
      break;
    case LOW_STATE:
      if (gasLevel > 125 + HYST) currentState = MEDIUM_STATE;
      else if (gasLevel < 105 - HYST) currentState = OFF_STATE;
      break;
    case MEDIUM_STATE:
      if (gasLevel > 145 + HYST) currentState = HIGH_STATE;
      else if (gasLevel < 115 - HYST) currentState = LOW_STATE;
      break;
    case HIGH_STATE:
      if (gasLevel < 145 - HYST) currentState = MEDIUM_STATE;
      break;
  }
}

// =======================================
// AUTO RESET
// =======================================
void AutoResetCheck() {
  if (mode == MANUAL_MODE && currentState == OFF_STATE) {
    if (offStartTime == 0) offStartTime = millis();
    if (millis() - offStartTime > 2000) {
      mode = AUTO_MODE;
      lastState = -1;
    }
  } else offStartTime = 0;
}

// =======================================
// BUZZER TEMP MUTE TIMER
// =======================================
void BuzzerMuteTimer() {
  if (buzzerTempMuted && millis() - muteStartTime > 10000)
    buzzerTempMuted = false;
}

// =======================================
// APPLY OUTPUTS (now shows RPM)
// =======================================
void ApplyOutputs() {

  // Emergency override
  if (emergencyActive) {
    analogWrite(pwmA, 0); // full fan speed
    digitalWrite(red, HIGH);
    digitalWrite(green, LOW);
    digitalWrite(blue, LOW);

    if (!buzzerDisabled && !buzzerTempMuted) digitalWrite(buzzer, HIGH);
    else digitalWrite(buzzer, LOW);

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print(zoneName);
    lcd.setCursor(0,1);
    lcd.print("GAS EMERGENCY!");
    lastState = -1;
    return;
  }

  static unsigned long lastDisplayUpdate = 0;
  if (currentState == lastState && millis() - lastDisplayUpdate < 10000) return;
  lastDisplayUpdate = millis();

  lcd.clear();
  if (currentState != OFF_STATE) {
    lcd.setCursor(0,0);
    lcd.print(zoneName);
  }

  lcd.setCursor(0,1);
  switch (currentState) {
    case OFF_STATE:
      analogWrite(pwmA, 255);
      lcd.print("OFF ");
      break;
    case LOW_STATE:
      analogWrite(pwmA, 120);
      lcd.print("Level 1 ");
      break;
    case MEDIUM_STATE:
      analogWrite(pwmA, 70);
      lcd.print("Level 2 ");
      break;
    case HIGH_STATE:
      analogWrite(pwmA, 25);
      lcd.print("Level 3 ");
      break;
  }

 /* lcd.setCursor(10,1);
  lcd.print(fanRPM);
  lcd.print("RPM");*/

  lcd.setCursor(9,0); lcd.print("F1:");
  lcd.print(fan1RPM); lcd.print(" ");
  lcd.setCursor(9,1); lcd.print("F2:");
  lcd.print(fan2RPM);
  lcd.print("RPM");
  

  digitalWrite(buzzer, LOW);
  digitalWrite(red, currentState == HIGH_STATE);
  digitalWrite(green, currentState == LOW_STATE);
  digitalWrite(blue, currentState == MEDIUM_STATE);

  if (buzzerTempMuted) Serial.println("Buzzer Temp Muted");
  if (buzzerDisabled) Serial.println("Buzzer Temp Muted");

  if (currentState != OFF_STATE)
    lcd.print(mode == AUTO_MODE ? " A" : " M");

  lastState = currentState;
  if (fan1Fault || fan2Fault) {
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("FAN ERROR!");

  lcd.setCursor(0,1);
  if (fan1Fault) lcd.print("F1 ");
  if (fan2Fault) lcd.print("F2 ");

  /*digitalWrite(buzzer, HIGH);*/
  return;
  }
  
}

// =======================================
// LOOP
// =======================================
void loop() {
  SafetyMonitor();
  ButtonControl();
  if (mode == AUTO_MODE) AutoControl();
  AutoResetCheck();
  BuzzerMuteTimer();

  calculateRPMs();
  checkFanHealth();
  ApplyOutputs();
}
