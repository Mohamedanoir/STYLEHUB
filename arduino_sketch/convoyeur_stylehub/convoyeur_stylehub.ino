#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>

// =====================================================================
//  Convoyeur STYLEHUB - communication avec l'application Qt (9600 bauds)
//  Messages envoyes (1 ligne = 1 message) :
//    ID:12     ID article valide au clavier
//    COUNT:5   5e article detecte pour cet ID
//    ALARM     aucun article depuis 7 s (repete toutes les 2 s)
//    OK        alarme terminee (un article est passe)
//    STOP      session terminee (touche D)
// =====================================================================

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= KEYPAD =================
const byte ROWS = 4;
const byte COLS = 4;

char hexaKeys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};

Keypad customKeypad = Keypad(makeKeymap(hexaKeys), rowPins, colPins, ROWS, COLS);

// ================= ULTRASONIC =================
const int trigPin = A0;
const int echoPin = A1;
const float DETECTION_DISTANCE = 5.0;

// ================= MOTOR =================
const int IN1 = 11;
const int IN2 = 12;
const int ENA = 10;
const int MOTOR_SPEED = 130;

// ================= BUZZER =================
const int buzzerPin = 13;

// ================= LEDs =================
const int led1 = A3;
const int led2 = A2;

// ================= SETTINGS =================
const unsigned long NO_ARTICLE_TIMEOUT = 7000;
const unsigned long BLINK_INTERVAL = 300;
const unsigned long DETECTION_COOLDOWN = 1000;
const unsigned long ALARM_REPEAT_INTERVAL = 2000;

// ================= VARIABLES =================
String enteredID = "";

unsigned long counter = 0;

unsigned long lastDetectionTime = 0;
unsigned long lastCountTime = 0;
unsigned long blinkTimer = 0;
unsigned long lastAlarmMsgTime = 0;

bool alarmState = false;
bool objectDetected = false;

// ================= STATES =================
enum SystemState { ENTER_ID, RUNNING, ALARM };
SystemState currentState = ENTER_ID;


// ================= MOTOR CONTROL =================
void runMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  analogWrite(ENA, MOTOR_SPEED);
}

void stopMotor() {
  analogWrite(ENA, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}


// ================= ULTRASONIC =================
float getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 25000);
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}


// ================= ALARM =================
void stopAlarm() {
  digitalWrite(led2, LOW);
  noTone(buzzerPin);
  alarmState = false;
}

void activateAlarm() {
  if (millis() - blinkTimer >= BLINK_INTERVAL) {
    blinkTimer = millis();
    alarmState = !alarmState;
    digitalWrite(led2, alarmState);
    if (alarmState) tone(buzzerPin, 2000);
    else noTone(buzzerPin);
  }
}


// ================= LCD =================
void showCount() {
  lcd.setCursor(0, 0);
  lcd.print("Articles Count:");
  lcd.setCursor(0, 1);
  lcd.print(counter);
  lcd.print("              ");
}

void showWelcome() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("BIENVENUE!");
  lcd.setCursor(0, 1);
  lcd.print("Enter ID (2)");
}

void showID() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ID: ");
  lcd.print(enteredID);
  lcd.setCursor(0, 1);
  lcd.print("* = VALIDATE");
}

void showAlarm() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("NO ARTICLE!");
  lcd.setCursor(0, 1);
  lcd.print("CHECK CONVEYOR");
}


// ================= MESSAGES VERS QT =================
void sendCount() {
  Serial.print("COUNT:");
  Serial.println(counter);
}


// ================= SETUP =================
void setup() {
  Serial.begin(9600);
  Wire.begin();

  lcd.init();
  lcd.backlight();

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENA, OUTPUT);

  pinMode(buzzerPin, OUTPUT);

  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);

  stopMotor();
  stopAlarm();
  digitalWrite(led1, LOW);

  showWelcome();
}


// ================= MAIN LOOP =================
void loop() {

  char key = customKeypad.getKey();

  // Touche D : terminer la session et revenir a la saisie d'un nouvel ID
  if (key == 'D' && currentState != ENTER_ID) {
    stopMotor();
    stopAlarm();
    digitalWrite(led1, LOW);
    enteredID = "";
    currentState = ENTER_ID;
    showWelcome();
    Serial.println("STOP");
    return;
  }

  // =====================================
  // ENTER ID
  // =====================================
  if (currentState == ENTER_ID) {

    if (key) {

      if (key >= '0' && key <= '9' && enteredID.length() < 2) {
        enteredID += key;
        showID();
      }

      if (key == '#') {
        enteredID = "";
        showID();
      }

      if (key == '*' && enteredID.length() == 2) {

        counter = 0;
        lastDetectionTime = millis();
        lastCountTime = 0;
        objectDetected = false;

        stopAlarm();
        digitalWrite(led1, LOW);

        // >>> ID envoye a Qt (ex. "ID:12")
        Serial.print("ID:");
        Serial.println(enteredID);

        lcd.clear();
        showCount();
        runMotor();
        currentState = RUNNING;
      }
    }
  }

  // =====================================
  // RUNNING - CONTINUOUS CONVEYOR
  // =====================================
  else if (currentState == RUNNING) {

    float distance = getDistance();

    if (distance > 0 && distance < DETECTION_DISTANCE) {

      lastDetectionTime = millis();

      if (!objectDetected && millis() - lastCountTime >= DETECTION_COOLDOWN) {
        counter++;
        lastCountTime = millis();
        objectDetected = true;
        digitalWrite(led1, HIGH);
        showCount();
        sendCount();                     // >>> COUNT:n
      }
    }
    else {
      objectDetected = false;
      digitalWrite(led1, LOW);
    }

    // Aucun article pendant 7 secondes -> alarme
    if (millis() - lastDetectionTime >= NO_ARTICLE_TIMEOUT) {
      stopMotor();
      currentState = ALARM;
      blinkTimer = millis();
      lastAlarmMsgTime = millis();
      alarmState = false;
      showAlarm();
      Serial.println("ALARM");            // >>> probleme avec l'article
    }
    else {
      runMotor();
    }
  }

  // =====================================
  // ALARM
  // =====================================
  else if (currentState == ALARM) {

    stopMotor();
    activateAlarm();

    // ALARM repete : Qt reste informe meme s'il a ete lance apres l'alarme
    if (millis() - lastAlarmMsgTime >= ALARM_REPEAT_INTERVAL) {
      lastAlarmMsgTime = millis();
      Serial.println("ALARM");
    }

    float distance = getDistance();

    if (distance > 0 && distance < DETECTION_DISTANCE) {

      stopAlarm();
      counter++;
      objectDetected = true;
      digitalWrite(led1, HIGH);
      lastDetectionTime = millis();
      lastCountTime = millis();
      currentState = RUNNING;

      lcd.clear();
      showCount();
      runMotor();

      Serial.println("OK");               // >>> alarme terminee
      sendCount();                         // >>> COUNT:n
    }
  }
}
