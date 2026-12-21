#include <SevSeg.h>
SevSeg sevseg;

#define StartLED PB6     // LED Pin
#define GrillLED PB7     // LED Pin
#define buzzerPin PB5    // Buzzer Pin
#define startBTN PA9     // Start Button
#define stopBTN PA10     // Stop Button
#define doorBTN PA11     // Door Button
#define grillButton PB7  // Door Button
// #define onBTN PA1     // Door Button

// Variables
int current = 0;
int incurrent = 0;

bool is_start = false;
bool is_grill_on = false;
bool is_buzz = false;
bool is_high = false;
bool is_pause = false;
bool door_open = false;
bool OOOOO = true;
byte numDigits = 3;
char displayStr[8];  // Buffer for formatted output

// byte digitPins[] = { PB1, PA0, PB6 };
byte digitPins[] = { PA0, PA3, PA4 };

// byte segmentPins[] = { PB0, PB7, PA3, PA5, PA6, PA7, PA2, PB1 };
byte segmentPins[] = { PA1, PA5, PA14, PB3, PB4, PA2, PA13, PA15 };

unsigned long lasttinmepress = 0;
unsigned long buzzerlasttime = 0;
unsigned long buzzerlasttimeS = 0;
unsigned long stotime = 0;
unsigned long currentMillis;
void clearDisplay() {
  // Turn off all segments
  for (byte i = 0; i < 8; i++) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], HIGH);
  }
  for (byte i = 0; i < numDigits; i++) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], HIGH);
  }
}
void setup() {
  pinMode(StartLED, OUTPUT);
  pinMode(PB1, OUTPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(grillButton, INPUT);

  pinMode(startBTN, INPUT);
  pinMode(doorBTN, INPUT);
  pinMode(stopBTN, INPUT);
  // pinMode(onBTN, INPUT);
  digitalWrite(PB1, HIGH);
  // SevSeg Initialization

  bool resistorsOnSegments = true;
  byte hardwareConfig = COMMON_ANODE;

  sevseg.begin(hardwareConfig, numDigits, digitPins, segmentPins, resistorsOnSegments,
               false, true, false);
  // clearDisplay();
  sevseg.setBrightness(90);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(StartLED, LOW);
}

void loop() {
  currentMillis = millis();
  if (OOOOO) {
    handleDisplay();
  }
  handleDoorButton();
  handleGrillButton();
  handleStartButton();
  handleStopButton();
  handleCountdown();
  sevseg.refreshDisplay();
}

// Function to handle the 7-segment display update
void handleDisplay() {
  static unsigned long lastUpdate = 0;
  if (currentMillis - lastUpdate >= 1000) {
    lastUpdate += 1000;
    if (current < 60) {
      // Display seconds directly without a decimal
      sevseg.setNumber(current, -1);

    } else {
      if (current % 60 == 0) {  // If exact minute
        int minutes = current / 60;
        if (minutes > 9) {
          sprintf(displayStr, "%d.00", minutes);  // Example: 10 min → "10.00"
        } else {
          sprintf(displayStr, "%d.00", minutes);  // Example: 1 min → "1.00"
        }
      } else {
        int minutes = current / 60;  // Extract minutes
        int seconds = current % 60;  // Extract seconds

        sprintf(displayStr, "%d.%02d", minutes, seconds);  // Format "1.30", "2.00"
      }

      sevseg.setChars(displayStr);
    }
  }
}

void handleDoorButton() {
  if (digitalRead(doorBTN) == HIGH && !door_open) {
    pauseSystem();

    door_open = true;
  } else if (door_open && digitalRead(doorBTN) == LOW) {
    door_open = false;
  }
}
void handleGrillButton() {
  if (digitalRead(grillButton) == LOW && !is_grill_on) {
    buzzerFeedback();
    is_grill_on = true;
    resetSystem2();
  } else if (digitalRead(grillButton) == LOW && is_grill_on) {
    buzzerFeedback();
    is_grill_on = false;
    resetSystem2();
  }
}
// Function to handle the start button
void handleStartButton() {

  if (digitalRead(startBTN) == LOW && !is_high) {
    if (!is_start) {
      buzzerFeedback();
    }
    if (isStartButtonPressedQuickly()) {
      current += 30;  // Add 30 seconds
      incurrent = current;
      is_high = true;
      lasttinmepress = currentMillis;
      digitalWrite(StartLED, LOW);
    } else if (current > 0 && is_pause && !door_open) {
      resumeSystem();
    }
  } else {
    if (!is_start && !is_buzz) digitalWrite(buzzerPin, LOW);
    if (digitalRead(startBTN) == HIGH) is_high = false;

    if (shouldStartAutomatically()) startSystem();
    if ((currentMillis - buzzerlasttimeS) > 100 && (currentMillis - buzzerlasttimeS) < 500 && is_buzz) {
      is_buzz = false;
      digitalWrite(buzzerPin, LOW);
    }
  }

}


void handleStopButton() {
  if (digitalRead(stopBTN) == LOW) {
    buzzerFeedback();
    if (shouldResetSystem()) {
      resetSystem();
    } else if (is_start) {
      pauseSystem();
      stotime = currentMillis;
    }
  }
}
void handleCountdown() {

  if (is_start && !is_pause && !door_open && current > 0) {

    if (currentMillis - buzzerlasttime >= 1000) {

      current--;
      if (current <= 3) digitalWrite(buzzerPin, HIGH);

      buzzerlasttime = currentMillis;

    } else if (currentMillis - buzzerlasttime >= 500) {
      digitalWrite(buzzerPin, LOW);
    }
  } else if (is_start && current == 0) {
    resetSystem();
  }
}

// Helper Functions
void startSystem() {
  is_start = true;
  is_pause = false;
  digitalWrite(StartLED, HIGH);
}

void pauseSystem() {
  is_start = false;
  is_pause = true;
  digitalWrite(StartLED, LOW);
}

void resetSystem() {
  is_start = false;
  is_pause = false;
  current = 0;
  is_grill_on = false;
  incurrent = 0;
  digitalWrite(StartLED, LOW);
}
void resetSystem2() {
  is_start = false;
  is_pause = false;
  current = 0;
  incurrent = 0;
  digitalWrite(StartLED, LOW);
}
void resumeSystem() {
  is_start = true;
  is_pause = false;
  digitalWrite(StartLED, HIGH);
}

void buzzerFeedback() {
  is_buzz = true;
  buzzerlasttimeS = currentMillis;
  digitalWrite(buzzerPin, HIGH);
}

bool isStartButtonPressedQuickly() {
  return ((!is_start && (!is_pause || door_open)) && (currentMillis - lasttinmepress) <= 1900 && (currentMillis - lasttinmepress) > 500) || current == 0;
}

bool shouldStartAutomatically() {
  return (!is_start && !is_pause && !door_open && (currentMillis - lasttinmepress) >= 2000) && current > 0;
}

bool shouldResetSystem() {
  return (!is_start || door_open || is_pause) && (currentMillis - stotime) >= 500;
}
