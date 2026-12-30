#include <Keypad.h>
#include <string.h>

// ISD1820
const byte REC = 11;
const byte PLAYE = 12;
const byte PLAYL = 13;

// LEDs
const byte GREEN_LED = A0;
const byte RED_LED = A1;

// 4 x 4 keypad wiring (same pinout as the original sketch)
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

char commandID[12];
char selectedID[12];
char pendingID[12];
byte indexID = 0;
bool waitingForApp = false;

char serialLine[96];
byte serialIndex = 0;
unsigned long greenLedUntil = 0;
unsigned long redLedUntil = 0;
unsigned long playPulseUntil = 0;

void clearCommand() {
  indexID = 0;
  commandID[0] = '\0';
}

void showCommand() {
  Serial.print(F("Command ID: CMD-"));
  Serial.println(commandID);
  Serial.print(F("ID|"));
  Serial.println(commandID);
}

void sendAction(const char *action) {
  if (waitingForApp) {
    Serial.println(F("Wait for the current request to finish."));
    return;
  }
  const char *targetID = indexID > 0 ? commandID : selectedID;
  if (targetID[0] == '\0') {
    Serial.println(F("Enter a command number first, or wait for the current request."));
    return;
  }
  strncpy(pendingID, targetID, sizeof(pendingID) - 1);
  pendingID[sizeof(pendingID) - 1] = '\0';
  if (strcmp(action, "LOOKUP|") == 0)
    selectedID[0] = '\0';

  Serial.print(F("Command ID: CMD-"));
  Serial.println(pendingID);
  if (indexID > 0) {
    Serial.print(F("ID|"));
    Serial.println(pendingID);
  }
  Serial.print(action);
  Serial.println(pendingID);
  waitingForApp = true;
}

void startPlayPulse() {
  digitalWrite(PLAYE, HIGH);
  playPulseUntil = millis() + 200UL;
}

void clearLeds() {
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  greenLedUntil = 0;
  redLedUntil = 0;
}

void handleAppLine(char *line) {
  if (strcmp(line, "LED_GREEN") == 0) {
    digitalWrite(RED_LED, LOW);
    redLedUntil = 0;
    digitalWrite(GREEN_LED, HIGH);
    greenLedUntil = millis() + 1500UL;
  } else if (strcmp(line, "LED_RED") == 0) {
    digitalWrite(GREEN_LED, LOW);
    greenLedUntil = 0;
    digitalWrite(RED_LED, HIGH);
    redLedUntil = millis() + 1500UL;
  } else if (strcmp(line, "LED_OFF") == 0) {
    clearLeds();
  } else if (strcmp(line, "PLAY") == 0) {
    startPlayPulse();
  } else if (strncmp(line, "RESULT|OK|", 10) == 0) {
    Serial.print(F("Commande valide, statut : "));
    Serial.println(line + 10);
    if (strcmp(line + 10, "SUPPRIMEE") == 0) {
      selectedID[0] = '\0';
      clearCommand();
    } else {
      strncpy(selectedID, pendingID, sizeof(selectedID) - 1);
      selectedID[sizeof(selectedID) - 1] = '\0';
    }
    waitingForApp = false;
    clearCommand();
  } else if (strncmp(line, "RESULT|ERROR|", 13) == 0) {
    Serial.print(F("Erreur : "));
    Serial.println(line + 13);
    waitingForApp = false;
    clearCommand();
  } else if (strcmp(line, "R") == 0 || strcmp(line, "r") == 0) {
    digitalWrite(REC, HIGH);
    Serial.println(F("RECORDING STARTED"));
  } else if (strcmp(line, "S") == 0 || strcmp(line, "s") == 0) {
    digitalWrite(REC, LOW);
    Serial.println(F("RECORDING STOPPED"));
  } else if (strcmp(line, "P") == 0 || strcmp(line, "p") == 0) {
    startPlayPulse();
  }
}

void readSerialLines() {
  while (Serial.available() > 0) {
    const char ch = (char)Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      serialLine[serialIndex] = '\0';
      if (serialIndex > 0) handleAppLine(serialLine);
      serialIndex = 0;
    } else if (serialIndex < sizeof(serialLine) - 1) {
      serialLine[serialIndex++] = ch;
    } else {
      serialIndex = 0;
    }
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(REC, OUTPUT);
  pinMode(PLAYE, OUTPUT);
  pinMode(PLAYL, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  digitalWrite(REC, LOW);
  digitalWrite(PLAYE, LOW);
  digitalWrite(PLAYL, LOW);
  clearLeds();
  clearCommand();

  Serial.println(F("STYLEHUB - COMMAND MANAGEMENT"));
  Serial.println(F("ID then D=search, A=ready, B=in progress, #=cancel, C=delete if cancelled"));
  Serial.println(F("*=clear number; Serial Monitor commands: R=record, S=stop, P=play"));
}

void loop() {
  readSerialLines();

  const char key = keypad.getKey();
  if (key) {
    if (key >= '0' && key <= '9') {
      if (!waitingForApp && indexID < sizeof(commandID) - 1) {
        if (indexID == 0)
          selectedID[0] = '\0';
        commandID[indexID++] = key;
        commandID[indexID] = '\0';
        showCommand();
      }
    } else if (key == '*') {
      clearCommand();
      selectedID[0] = '\0';
      waitingForApp = false;
      clearLeds();
      Serial.println(F("ID|"));
      Serial.println(F("COMMAND NUMBER CLEARED"));
    } else if (key == 'D') {
      sendAction("LOOKUP|");
    } else if (key == 'A') {
      sendAction("SET|READY|");
    } else if (key == 'B') {
      sendAction("SET|PROGRESS|");
    } else if (key == '#') {
      sendAction("SET|CANCEL|");
    } else if (key == 'C') {
      sendAction("DELETE|");
    }
  }

  const unsigned long now = millis();
  if (greenLedUntil && (long)(now - greenLedUntil) >= 0) {
    digitalWrite(GREEN_LED, LOW);
    greenLedUntil = 0;
  }
  if (redLedUntil && (long)(now - redLedUntil) >= 0) {
    digitalWrite(RED_LED, LOW);
    redLedUntil = 0;
  }
  if (playPulseUntil && (long)(now - playPulseUntil) >= 0) {
    digitalWrite(PLAYE, LOW);
    playPulseUntil = 0;
  }
}
