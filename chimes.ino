#include <Stepper.h>
#include <Debouncer.h>
#include <LowPower.h>

// https://lastminuteengineers.com/28byj48-stepper-motor-arduino-tutorial/
const int stepsPerRevolution = 2048;
Stepper stepper(stepsPerRevolution, 8,10,9,11);

// https://www.makerguides.com/control-a-solenoid-with-arduino/
const int hourChimePin = 7;

// trigger movement -- fires at the top of the hour
int duration_ms = 50;
const int triggerPin = 5;
const Debouncer triggerDebouncer = Debouncer(triggerPin, duration_ms);

// https://mechatronicslab.net/counter-with-push-button-using-arduino/
// https://docs.arduino.cc/learn/electronics/stepper-motors/
const int hourButtonPin = 6;
const Debouncer hourButtonDebouncer = Debouncer(hourButtonPin, duration_ms);

int hourCount = 0;
int quarterHour = 0;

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


volatile bool triggered = false;
void wakeUp() {
  triggered = true;
}

const int wakeUpPin = 2; // Must be pin 2 or 3 for external interrupt on Arduino Uno

void setup() {
  Serial.begin(9600);

  // trigger top-of-hour
  pinMode(triggerPin, INPUT_PULLUP);
  triggerDebouncer.subscribe(Debouncer::Edge::FALL, [](const int state) {
    // HIGH -> LOW, i.e. PULLUP
    // determine whether the trigger movement has fired the top of the hour
    // (if so, run the chimes and count the hours)

    // do the thing, then increment the hour and reset the quarter counter;
    runTheChimesAndCount(hourCount, quarterHour);
  
    // increment hour count (looping around if past midnight)
    hourCount++;
    if (hourCount > 11) {
      hourCount = 0;
    }
    // reset quarter-count
    quarterHour=0;
    Serial.print("New hour: ");
    Serial.println(hourCount);
  });

  pinMode(hourButtonPin, INPUT_PULLUP);
  hourButtonDebouncer.subscribe(Debouncer::Edge::FALL, [](const int state) {
    // HIGH -> LOW, i.e. PULLUP
    // determine whether the hour chime has fired
    // (if so, count the hour)
    hourCount++;
    quarterHour = 0;
    if (hourCount > 11) {
      hourCount = 0;
    }
    Serial.print("Increment pressed: ");
    Serial.println(hourCount);
  });
  
  // for changing the hour
  // for solenoid to count the hour
  pinMode(hourChimePin, OUTPUT);

  pinMode(wakeUpPin, INPUT_PULLUP);

}

bool setupMode = true;

void loop() {
  stepper.setSpeed(17);

  if (setupMode) {
    // allow hourButtonDebouncer
    hourButtonDebouncer.update();

    // if 1 minute has passed then leave setup mode

  }

  // Allow wake up pin to trigger interrupt on HIGH (rising edge).
  // Note: Only pins 2 and 3 support external interrupts on Arduino Uno
  attachInterrupt(digitalPinToInterrupt(wakeUpPin), wakeUp, RISING);

  // Enter power down state with ADC and BOD module disabled.
  // Wake up when wake up pin goes HIGH (rising edge).
  LowPower.powerDown(SLEEP_FOREVER, ADC_OFF, BOD_OFF); 

  Serial.println("waked up");
    
  // Disable external pin interrupt on wake up pin.
  detachInterrupt(digitalPinToInterrupt(wakeUpPin)); 
    
  if (triggered) {
    Serial.println("TRIGGERED");
    triggered = false;
  }


  triggerDebouncer.update();


}
