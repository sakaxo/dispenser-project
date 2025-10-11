
#include <LiquidCrystal_I2C.h>

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// volume options in ml
int volumeOptions[] = {50, 100, 150, 200};
int selectedVolumeIndex = 0;
int currentVolume = 50;
int adjustVolumeFactor = 50;
int maxVolume = 500;

// button pins
int button50mlPin = 6;
int button100mlPin = 3;
int button150mlPin = 4;
int button200mlPin = 5;

int increaseVolumeButtonPin = 7;
int decreaseVolumeButtonPin = 8;

int startDispensingButtonPin  = 9;
int pauseDispensingButtonPin = 10;
int cancelDispensingButtonPin = 12;

// pump pin
int pumpPin = 13;

// === Flow sensor setup ===
const int flowPin = 2;   // use interrupt-capable pin if possible (2 or 3 on UNO/Nano)
volatile unsigned long pulseCount = 0;
float calibrationFactor = 450.0;   //488 pulses per litre from calibration

// states
bool isDispensing = false;
bool isPaused = false;

// ISR for counting pulses
void countPulse() {
  pulseCount++;
}

// return total dispensed volume in ml
float getDispensedVolumeML() {
  float litres = pulseCount / calibrationFactor;
  return litres * 1000.0; // convert to ml
}

void setup() {
  // LCD init
  lcd.init();
  lcd.backlight();
  lcd.print("Xonovate Code");
  lcd.setCursor(0, 1);
  lcd.print("Champions");
  delay(9000);
  lcd.clear();

  // button setup
  pinMode(button50mlPin, INPUT_PULLUP);
  pinMode(button100mlPin, INPUT_PULLUP);
  pinMode(button150mlPin, INPUT_PULLUP);
  pinMode(button200mlPin, INPUT_PULLUP);
  pinMode(increaseVolumeButtonPin, INPUT_PULLUP);
  pinMode(decreaseVolumeButtonPin, INPUT_PULLUP);
  pinMode(startDispensingButtonPin, INPUT_PULLUP);
  pinMode(pauseDispensingButtonPin, INPUT_PULLUP);
  pinMode(cancelDispensingButtonPin, INPUT_PULLUP);

  pinMode(pumpPin, OUTPUT);
  digitalWrite(pumpPin, LOW);

  // flow sensor setup
  pinMode(flowPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(flowPin), countPulse, RISING);

  showVolume();
}

void loop() {
  // check preset buttons
  if (digitalRead(button50mlPin) == LOW) setVolume(0);
  if (digitalRead(button100mlPin) == LOW) setVolume(1);
  if (digitalRead(button150mlPin) == LOW) setVolume(2);
  if (digitalRead(button200mlPin) == LOW) setVolume(3);

  // check increase/decrease
  if (digitalRead(increaseVolumeButtonPin) == LOW) {
    adjustVolume(adjustVolumeFactor);
    delay(200);
  }
  if (digitalRead(decreaseVolumeButtonPin) == LOW) {
    adjustVolume(-adjustVolumeFactor);
    delay(200);
  }

  // start dispensing
  if (digitalRead(startDispensingButtonPin) == LOW && !isDispensing) {
    startDispensing();
  }

  // pause dispensing
  if (digitalRead(pauseDispensingButtonPin) == LOW && isDispensing) {
    togglePause();
    delay(300);
  }

  // cancel dispensing
  if (digitalRead(cancelDispensingButtonPin) == LOW && isDispensing) {
    cancelDispensing();
  }

  // monitor dispensing progress
  if (isDispensing && !isPaused) {
    float dispensed = getDispensedVolumeML();
    if (dispensed >= currentVolume) {
      stopDispensing();
    }
  }
}

void setVolume(int index) {
  selectedVolumeIndex = index;
  currentVolume = volumeOptions[index];
  showVolume();
  delay(300);
}

void adjustVolume(int change) {
  currentVolume += change;
  if (currentVolume < adjustVolumeFactor) currentVolume = adjustVolumeFactor;
  showVolume();
}
// display current volume on LCD
void showVolume() {
  lcd.clear();
  lcd.print("Selected Volume ");
  lcd.setCursor(0,1);
  lcd.print("Vol: ");
  lcd.print(currentVolume);
  lcd.print("ml");
}

// start dispensing process
void startDispensing() {
  pulseCount = 0;  // reset counter
  isDispensing = true;
  isPaused = false;
  lcd.clear();
  lcd.print("Dispensing...");
  lcd.setCursor(0,1);
  lcd.print(currentVolume);
  lcd.print(" ml");
  digitalWrite(pumpPin, HIGH);
}

// stop dispensing process
void stopDispensing() {
  isDispensing = false;
  digitalWrite(pumpPin, LOW);
  float dispensed = getDispensedVolumeML();
  lcd.clear();
  lcd.print("Done: ");
  lcd.print(dispensed, 0); // no decimals, whole ml
  lcd.print("ml");
  delay(2000);
  showVolume();
}

// toggle pause state
void togglePause() {
  if (isPaused) {
    lcd.clear();
    lcd.print("Resuming...");
    digitalWrite(pumpPin, HIGH);
    isPaused = false;
  } else {
    lcd.clear();
    lcd.print("Paused");
    digitalWrite(pumpPin, LOW);
    isPaused = true;
  }
}

// cancel dispensing process
void cancelDispensing() {
  isDispensing = false;
  isPaused = false;
  digitalWrite(pumpPin, LOW);
  lcd.clear();
  lcd.print("Cancelled");
  delay(1000);
  showVolume();
}
