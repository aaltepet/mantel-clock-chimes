#include <Debouncer.h>
#include <Stepper.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>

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
    //Serial.println("full revolution");
    stepper.step(stepsPerRevolution);
    delay(500);
    countTheHours(hour);
  }
  else if (quarter == 1) {
    //Serial.println("1: 1/4 rev");
    stepper.step(stepsPerRevolution/4);
  }
  else if (quarter == 2) {
    //Serial.println("2: 1/2 rev");
    stepper.step(stepsPerRevolution/2);
  }
 else  if (quarter == 3) {
    //Serial.println("3: 1/4 rev");
    stepper.step(stepsPerRevolution/4);
  }
}

// Old interrupt-based wake-up code (commented out)
volatile bool topOfHourTriggered = false;
void topOfHourWakeUp() {
  topOfHourTriggered = true;
}
const int wakeUpPin = 2; // Must be pin 2 or 3 for external interrupt on Arduino Uno

volatile bool wdt_triggered = false;

// Watchdog interrupt service routine
ISR(WDT_vect) {
  wdt_triggered = true;
}

// Function to sleep for approximately 5 seconds using watchdog timer
void sleepFor5Seconds() {
  // Disable watchdog if it was previously enabled
  wdt_disable();
  
  // Clear any previous watchdog interrupt flag
  wdt_triggered = false;
  
  // Enable watchdog interrupt mode (not reset mode)
  // WDTO_4S = 4 seconds, WDTO_1S = 1 second
  // We'll do 4 seconds + 1 second = 5 seconds total
  wdt_enable(WDTO_4S);
  WDTCSR |= (1 << WDIE); // Enable watchdog interrupt (not reset)
  
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  sei(); // Enable interrupts
  sleep_cpu(); // Sleep for 4 seconds
  sleep_disable();
  
  // If we woke up from WDT, sleep for another 1 second
  if (wdt_triggered) {
    wdt_disable();
    wdt_triggered = false;
    wdt_enable(WDTO_1S);
    WDTCSR |= (1 << WDIE);
    
    sleep_enable();
    sleep_cpu(); // Sleep for 1 more second
    sleep_disable();
  }
  
  // Disable watchdog
  wdt_disable();
}

bool setupMode = true;
int setupStartTime = 0;

void setup() {
  // Initialize serial
  Serial.begin(9600);
  
  // trigger top-of-hour
  /*pinMode(triggerPin, INPUT_PULLUP);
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
    //Serial.print("New hour: ");
    //Serial.println(hourCount);
  });*/

  // for setting the hour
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
    countTheHours(hourCount);
    Serial.print("Increment pressed: ");
    Serial.println(hourCount);
    // reset the start time
    setupStartTime = millis();
  });

  // for changing the hour
  // for solenoid to count the hour
  pinMode(hourChimePin, OUTPUT);

  // Old interrupt-based wake-up setup (commented out - now using watchdog timer)
  // pinMode(wakeUpPin, INPUT_PULLUP);
  // attachInterrupt(digitalPinToInterrupt(wakeUpPin), wakeUp, FALLING);

  pinMode(wakeUpPin, INPUT_PULLUP);
  //attachInterrupt(digitalPinToInterrupt(wakeUpPin), wakeUp, FALLING);

}
//const int SETUP_MODE_TIME = 60000; // 60 seconds
const int SETUP_MODE_TIME = 6000; // 6 seconds

void doSetup() {
  if (setupStartTime == 0) {
    Serial.println("Poweron - entering startup mode");
    setupStartTime = millis();
  }
  // allow hourButtonDebouncer
  hourButtonDebouncer.update();
  
  // if 1 minute has passed then leave setup mode
  if (millis() - setupStartTime > SETUP_MODE_TIME) {
    Serial.println("Exiting startup mode");
    delay(1000);
    setupMode = false;
  }
}

void enterSleep() {
  // 1. Set the sleep mode to Power Down
  Serial.flush();
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  // 2. Disable unnecessary peripherals (e.g., the ADC, BOD) for maximum power saving
  // We use the full register names instead of helper functions:
  ADCSRA &= ~(1 << ADEN); // Disable ADC (Analog-to-Digital Converter)
  // Disable BOD (Brown-Out Detection) requires specific fuse settings or
  // more complex bootloader interaction, often skipped for simplicity 
  // unless you are optimizing to the absolute maximum.    sleep_enable();
  // 3. Enable the sleep instruction
  sleep_enable();

  // EIFR is the External Interrupt Flag Register. 
  // Bit 0 is for INT0 (Pin 2), Bit 1 is for INT1 (Pin 3).
  // Writing a 1 to it actually clears the "pending" interrupt.
  EIFR = bit(INTF0);  // Clear any "ghost" interrupts on Pin 2
  
  // 4. Attach the interrupt to the chosen pin (Interrupt 0 for D2)
  // We use FALLING assuming you connect the trigger to GND (INPUT_PULLUP)
  attachInterrupt(digitalPinToInterrupt(wakeUpPin), topOfHourWakeUp, FALLING); 
  // 5. Enter sleep mode! The MCU pauses here until the interrupt fires.
  sleep_cpu();
  // 6. Disable sleep mode right away
  sleep_disable();
  // 7. Detach the interrupt immediately to prevent re-triggering from bounce
  // or a long-closed switch.
  detachInterrupt(digitalPinToInterrupt(wakeUpPin));
  // 8. Re-enable ADC if you need it for anything later (like temperature sensors)
  ADCSRA |= (1 << ADEN);
}

void loop() {

  // The first minute of startup you can set the hours
  if (setupMode) {
    doSetup();
  } else {

    Serial.println("~~~");
    Serial.println("Going to sleep for trigger");
    Serial.println("~~~");
    enterSleep();

    const int wakeupTime = millis();

    if (topOfHourTriggered) {
      topOfHourTriggered = false;
  
      stepper.setSpeed(17);
  
      Serial.println("- WAKEUP");

      //runTheChimesAndCount(hourCount, quarterHour);
      runTheChimesAndCount(hourCount, 3);

      quarterHour = 1;
      hourCount++;
      if (hourCount > 11) {
        hourCount = 0;
      }

      // 3. Lockout period: Wait for the mechanical switch to physically open again
      // so we don't immediately wake back up.
      // If the trigger pin is LOW (0), the switch is still closed.
      while(digitalRead(wakeUpPin) == LOW) {
        delay(100); 
      }

      // 4. Brief debouncing delay after it opens and before going back to sleep
      Serial.println("---Loop Complete---");
      // 4. Brief debouncing delay after it opens and before going back to sleep

      //triggerDebouncer.update();
    } else {
      // a quarter-hour 

    }

    // Sleep for 5 seconds using watchdog timer
    //sleepFor5Seconds();
  }
}
