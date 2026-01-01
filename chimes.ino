// include the library code:
#include <LiquidCrystal.h>
#include <Stepper.h>
#include <Debouncer.h>

// https://docs.arduino.cc/learn/electronics/lcd-displays/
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

void loopLCD(int hourCounter, int quarterCounter) {
  lcd.setCursor(0, 1);
  lcd.print(hourCounter);
  lcd.print(' ');
  lcd.print(quarterCounter);
  lcd.print('     ');
}

// https://lastminuteengineers.com/28byj48-stepper-motor-arduino-tutorial/
const int stepsPerRevolution = 2048;
Stepper stepper(stepsPerRevolution, 8,10,9,11);

// trigger movement -- fires at the top of the hour
int duration_ms = 50;
const int triggerPin = 5;
const Debouncer triggerDebouncer = Debouncer(triggerPin, duration_ms);

// https://www.makerguides.com/control-a-solenoid-with-arduino/
const int hourChimePin = 7;

// https://mechatronicslab.net/counter-with-push-button-using-arduino/
// https://docs.arduino.cc/learn/electronics/stepper-motors/
const int hourButtonPin = 6;

void setup() {
  Serial.begin(9600);

  triggerDebouncer.subscribe(Debouncer::Edge::FALL, [](const int state) {
    // HIGH -> LOW, i.e. PULLUP
    // determine whether the trigger movement has fired the top of the hour
    // (if so, run the chimes and count the hours)

    // do the thing, then increment the hour and reset the quarter counter;
    runTheChimesAndCount(hourCount, quarterHour);
  
    // increment hour count (looping around if past midnight)
    hourCount++;
    if (hourCount == 12) {
      hourCount = 0;
    }
    // reset quarter-count
    quarterHour=0;
    Serial.print("New hour: ");
    Serial.println(hourCount);
  });

  // trigger top-of-hour
  //pinMode(triggerPin, INPUT_PULLUP);
  // for changing the hour
  pinMode(hourButtonPin, INPUT_PULLUP);
  // for solenoid to count the hour
  pinMode(hourChimePin, OUTPUT);
}

void countTheHours(int hour) {
  // activate the solenoid for each number
  Serial.print("Counting to: ");
  Serial.println(hour);
  for (int i = -1; i < hour; i++) {
    digitalWrite(hourChimePin, HIGH);
    delay(200);
    digitalWrite(hourChimePin, LOW);
    delay(200);
  }
  Serial.println("Counting complete");
}

int hourButtonState = 0;      // Variable for reading the button state
int lastHourButtonState = 0;  // Variable to store the previous state of the button
bool hourButtonPressed = false;  // Boolean flag to track button press

bool loopCounterButtonPress() {
  bool isPressed = false;
  // Read the current state of the button
  hourButtonState = digitalRead(hourButtonPin);
  // Check if the button has been pressed (LOW to HIGH transition)
  if (hourButtonState == LOW && lastHourButtonState == HIGH) {
    if (!hourButtonPressed) {
      isPressed = true;
    }
  }
  hourButtonPressed = (hourButtonState == LOW);
  lastHourButtonState = hourButtonState;
  return isPressed;
}

void runTheChimesAndCount(int hour, int quarter) {
  if (quarter == 0) { // full revolution
    Serial.println("full revolution");
    stepper.step(stepsPerRevolution);
    delay(500);
    countTheHours(hour);
  }
  else if (quarter == 1) {
    Serial.println("1: 1/4 rev");
    stepper.step(stepsPerRevolution/4);
  }
  else if (quarter == 2) {
    Serial.println("2: 1/2 rev");
    stepper.step(stepsPerRevolution/2);
  }
 else  if (quarter == 3) {
    Serial.println("3: 1/4 rev");
    stepper.step(stepsPerRevolution/4);
  }
}

int hourCount = 0;
int quarterHour = 0;

int lastTrigger = -1; //HIGH; // HIGH=not triggered
void loop() {
  stepper.setSpeed(17);

  if (loopCounterButtonPress()) {
    hourCount++;
    quarterHour = 0;
    if (hourCount > 11) {
      hourCount = 0;
    }
    Serial.print("Increment pressed: ");
    Serial.println(hourCount);
  }


  // sleep for 15 then run the 1/4 hour logic
 
}
