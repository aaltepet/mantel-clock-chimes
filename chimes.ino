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

int hourCount = 0; // start at 1
int quarterCount = 0; // always start at top-of-hour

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
  stepper.setSpeed(5);
  if (quarter == 0) { // full revolution
    //Serial.println("full revolution");
    stepper.step(-stepsPerRevolution);
    delay(500);
    countTheHours(hour);
  }
  else if (quarter == 1) {
    //Serial.println("1: 1/4 rev");
    stepper.step(-stepsPerRevolution/4);
  }
  else if (quarter == 2) {
    //Serial.println("2: 1/2 rev");
    stepper.step(-stepsPerRevolution/2);
  }
 else  if (quarter == 3) {
    //Serial.println("3: 1/4 rev");
    stepper.step(-stepsPerRevolution/4);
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

void enterTimedSleep(unsigned long ms) {
  Serial.flush();
  while (ms > 0) {
    byte ps;
    unsigned long sleepTime;

    // Determine the longest possible WDT interval for the remaining time
    if (ms >= 8000) { ps = WDTO_8S; sleepTime = 8000; }
    else if (ms >= 4000) { ps = WDTO_4S; sleepTime = 4000; }
    else if (ms >= 2000) { ps = WDTO_2S; sleepTime = 2000; }
    else if (ms >= 1000) { ps = WDTO_1S; sleepTime = 1000; }
    else if (ms >= 500)  { ps = WDTO_500MS; sleepTime = 500; }
    else if (ms >= 250)  { ps = WDTO_250MS; sleepTime = 250; }
    else if (ms >= 125)  { ps = WDTO_120MS; sleepTime = 125; }
    else if (ms >= 64)   { ps = WDTO_60MS; sleepTime = 64; }
    else if (ms >= 32)   { ps = WDTO_30MS; sleepTime = 32; }
    else                 { ps = WDTO_15MS; sleepTime = 16; }

    // Prepare the Watchdog
    wdt_enable(ps);
    WDTCSR |= (1 << WDIE); // Enable WDT interrupt mode instead of reset mode

    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    
    // Optional: Turn off ADC to save more power
    byte old_ADCSRA = ADCSRA;
    ADCSRA &= ~(1 << ADEN);

    sleep_cpu(); // Sleep occurs here

    // --- Woken Up ---
    sleep_disable();
    wdt_disable();
    ADCSRA = old_ADCSRA; // Restore ADC

    if (ms >= sleepTime) ms -= sleepTime;
    else ms = 0;
  }
}

void enterTopOfHourSleep() {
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

bool setupMode = true;
int setupStartTime = 0;

void setup() {
  // Initialize serial
  Serial.begin(9600);
  Serial.flush();
  
  // trigger top-of-hour
  /*pinMode(triggerPin, INPUT_PULLUP);
  triggerDebouncer.subscribe(Debouncer::Edge::FALL, [](const int state) {
    // HIGH -> LOW, i.e. PULLUP
    // determine whether the trigger movement has fired the top of the hour
    // (if so, run the chimes and count the hours)

    // do the thing, then increment the hour and reset the quarter counter;
    runTheChimesAndCount(hourCount, quarterCoun);

    // increment hour count (looping around if past midnight)
    hourCount++;
    if (hourCount > 11) {
      hourCount = 0;
    }
    // reset quarter-count
    quarterCount=0;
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
    quarterCount = 0;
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

const int MIN_15_MS = 900000;

void loop() {

  // The first minute of startup you can set the hours
  if (setupMode) {
    doSetup();
  } else {

    if (quarterCount == 0) { // top of hour, wait for the trigger
      Serial.println("Waiting for mechanical hour trigger...");

      enterTopOfHourSleep();
      
      // Once we are here, the clock physically hit the hour!
      Serial.println("TOP OF THE HOUR!");
      runTheChimesAndCount(hourCount, 0);
      
      // Prepare for the next quarter
      quarterCount = 1;
      hourCount++;
      if (hourCount > 11) {
        hourCount = 0;
      }
    } 
    else {
      Serial.print("Sleeping for quarter: ");
      Serial.println(quarterCount);

      // 15 minutes = 900,000 ms
      // We'll sleep for 15 mins (900000ms)
      //enterTimedSleep(MIN_15_MS);
      enterTimedSleep(4000); // 4 seconds

      // Wake up and play the appropriate chime
      Serial.print("Chiming for quarter: ");
      Serial.println(quarterCount);

      runTheChimesAndCount(hourCount, quarterCount);
      quarterCount++;
      if (quarterCount > 3) {
        quarterCount = 0;
      }
    }
  }
}
