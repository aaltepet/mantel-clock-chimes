// include the library code:
#include <LiquidCrystal.h>
#include <Stepper.h>

// initialize the library by associating any needed LCD interface pin
// with the arduino pin number it is connected to
const int rs = 13, en = 12, d4 = 5, d5 = 4, d6 = 3, d7 = 2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

void setupLCD() {
  // set up the LCD's number of columns and rows:
  lcd.begin(16, 2);
  // Print a message to the LCD.
  lcd.print("Clock hour:");
}

const int stepsPerRevolution = 2048;
Stepper stepper(stepsPerRevolution, 8,10,9,11);
void setupStepper() {
  //stepper.setSpeed(30);
}

const int hourChimePin = 7;
void setupHourChime() {
  pinMode(hourChimePin, OUTPUT);
}

const int hourButtonPin = 6;
int hourButtonState = 0;      // Variable for reading the button state
int lastHourButtonState = 0;  // Variable to store the previous state of the button
int counter = -1;          // Variable to store the count
bool hourButtonPressed = false;  // Boolean flag to track button press
void setupHourButton() {
  pinMode(hourButtonPin, INPUT_PULLUP);
}

int loopCounterButton() {
  // Read the current state of the button
  hourButtonState = digitalRead(hourButtonPin);
  // Check if the button has been pressed (LOW to HIGH transition)
  if (hourButtonState == LOW && lastHourButtonState == HIGH) {
    if (!hourButtonPressed) {
      counter++;
      if (counter > 11) {
        counter = 0;
      }
      //Serial.print("Counter: ");
      //Serial.println(counter);
    }
  }
  hourButtonPressed = (hourButtonState == LOW);
  lastHourButtonState = hourButtonState;
  return counter;
}

void setup() {
  Serial.begin(9600);
  setupHourChime();
  setupHourButton();
  setupLCD();
}

void loopLCD(int hourCounter, int quarterCounter) {
  lcd.setCursor(0, 1);
  lcd.print(counter);
  lcd.print(' ');
  lcd.print(quarterCounter);
  lcd.print(' ');
}

void countTheHours(int hour) {
  for (int i = -1; i < hour; i++) {
    Serial.println("Counting: " + hour);
    digitalWrite(hourChimePin, HIGH);
    delay(200);
    digitalWrite(hourChimePin, LOW);
    delay(200);
  }
}

int lastHourCount = -1;
int quarterHour = -1;
void loop() {
  stepper.setSpeed(10);
 
  const int hourCount = loopCounterButton();
  if (hourCount != lastHourCount) {
    quarterHour++;
    loopLCD(hourCount, quarterHour);
    if (quarterHour > 3) {
      quarterHour = 0;
    }
    Serial.print("Quarter: ");
    Serial.println(quarterHour);
    if (quarterHour == 0) { // full revolution
      Serial.println("full revolution");
      stepper.step(stepsPerRevolution);
      delay(200);
      countTheHours(hourCount);
    }
    if (quarterHour == 1) {
      Serial.println("1 1/4 rev");
      stepper.step(stepsPerRevolution/4);
    }
    if (quarterHour == 2) {
      Serial.println("2 1/2 rev");
      stepper.step(stepsPerRevolution/2);
    }
    if (quarterHour == 3) {
      Serial.println("3 1/4 rev");
      stepper.step(stepsPerRevolution/4);
    }
    Serial.println("complete");
    lastHourCount = hourCount;
  }
}
