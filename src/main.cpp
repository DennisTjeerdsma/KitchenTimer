#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels

// Declaring the input pins
const int buttonArrayLength = 4;
const int buttonPins[buttonArrayLength] = {12, 11, 8, 7};

// Declaring constant parameters;
unsigned long currentMillis = 0;
unsigned long previousMillis = 0;
unsigned long lastFlashMillis = 0;
unsigned long refreshMillis = 0;
const unsigned long setDelay = 1000;  // Delay is in milliseconds
unsigned long buttonDebounceDelay = 50;     // debounce delay in milliseconds
unsigned long lastDebounceTime[buttonArrayLength] = {0, 0, 0, 0};
unsigned long buttonPressStart[buttonArrayLength] = {0, 0, 0, 0};
unsigned long longPressTime = 2000;    // Long press functionality to enable
unsigned long flashInterval = 500;          // Delay to make timer flashing more fluid
bool longPressActive[buttonArrayLength] = {false, false, false, false};
bool flashState = true; 
const int timerCount = 4;
const int refreshRate = 50; // refresh rate in milliseconds

// Declaring variables
char timeStr[6];
char timerStr[8];
int buttonState[buttonArrayLength] = {LOW, LOW, LOW, LOW};
int lastButtonState[buttonArrayLength] = {LOW, LOW, LOW, LOW};
int timerState[4] = {0, 0, 0, 0};
int activeTimer = 0; 
int timers[4] = {600, 600, 600, 600};

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Declaring functions:
void displayScreen(int currentTime);
void formatTime(unsigned long seconds);
void handleButtonShortPress(int buttonNumber); 
void increaseTimer();
void decreaseTimer();
void switchTimer();

void setup() {
  Serial.begin(9600);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3D for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  for (int i = 0; i < buttonArrayLength; i++) {
    pinMode(buttonPins[i], INPUT);
  }
  delay(2000);

  // Initializing timer label
  sprintf(timerStr, "Timer %d", activeTimer + 1);

  // Populate base screen
  displayScreen(timers[activeTimer]);
}

void loop() {
  currentMillis = millis();

  for (int i = 0; i < buttonArrayLength; i++) {
    int reading = digitalRead(buttonPins[i]);

    // Debounce push button logic reset debouncetime if button input changes
    if (reading != lastButtonState[i]) {
      lastDebounceTime[i] = currentMillis;
    }

    // If debounce time is exceeded allow the timer state to change. Checks if the current reading matches the button state
    if (currentMillis - lastDebounceTime[i] > buttonDebounceDelay) {
      if (reading != buttonState[i]) {
        buttonState[i] = reading;

        // If the button one state is high (button is pressed) registrer the time that the button starts and set long press to false.
        if (buttonState[i] == HIGH ) {
          buttonPressStart[i] = currentMillis;
          longPressActive[i] = false;
        } else {
        // If the buttonstate is low, trigger the short press response;
          if (!longPressActive[i]) {
              handleButtonShortPress(i);
          }
        }
      }
    }

      // Adding the long press logic for the currently active timer
    if (i == 0 && buttonState[i] == HIGH && !longPressActive[i] && timerState[activeTimer] == LOW){
      if (currentMillis - buttonPressStart[i] > longPressTime) {
        longPressActive[i] = true;
      }
    }
    lastButtonState[i] = reading;
  }


    // Update flash state independently from timer
    if (currentMillis - lastFlashMillis > flashInterval) {
        lastFlashMillis = currentMillis;
        flashState = !flashState;
    }


    // Timer logic, counting down every second for all active timers
  if ((currentMillis - previousMillis) > setDelay) {
      previousMillis = currentMillis;
      
      // Iterate to timer states, if the state is high, decrement the timer.

      for (int i = 0; i < timerCount; i++) {
        if (timerState[i] == HIGH && timers[i] > 0) {
          timers[i]--;
        }
      }          
      // Printing some timer values to check functionality
      Serial.print("Timer 1: ");
      Serial.print(timers[0]);
      Serial.print(", Timer 2: ");
      Serial.println(timers[1]);
  }

  // Screen refresh independent of timer
    if (currentMillis - refreshMillis > refreshRate) { // refresh OLED every 50ms for smooth updates
        refreshMillis = currentMillis;
        displayScreen(timers[activeTimer]);
    }

}


void displayScreen(int currentTime)
{
  // Function that will generate individual Timer Screen 
  // Takes the current time as an input parameter
  // No return parameter.

  formatTime(currentTime);

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(3);
  display.setTextColor(WHITE);
  display.print(timerStr);

  // Only the long press of button 0 affects  this state
  display.setCursor(0, 32);
  if (longPressActive[0] == true && flashState) {
    display.print("     ");
  } else {
    display.print(timeStr);
  }
  display.display();
}

void formatTime(unsigned long seconds)
{
  // Function taking the current time in seconds as an input.
  // This function will convert the seconds time to the readable output format of 00:00
  // Function will modify the existing global buffer for timer;

  int secs = seconds%60;
  int minutes = seconds/60;

  sprintf(timeStr, "%02d:%02d", minutes, secs);  // Always two digits

}

void handleButtonShortPress(int buttonNumber) 
{
  // Function taking the following input paramter: int buttonNumber, should be less than 4.
  // This function handles the task assignment for each button.
  switch (buttonNumber)
  {
  case 0:
    timerState[activeTimer] = !timerState[activeTimer];
    break;
  case 1:
    increaseTimer();
      break;
  case 2:
    decreaseTimer();
    break;
  case 3:
    switchTimer();
    break;
  }
}

void increaseTimer()
{
  // Function taking no input parameters 
  // This function increases the timer each button click with 30 seconds
  timers[activeTimer] = timers[activeTimer] + 30;
}

void decreaseTimer()
{
  // Function taking no input parameters 
  // This function decreases the timer each button click with 30 seconds
  timers[activeTimer] = timers[activeTimer] - 30;
}

void switchTimer()
{
  if (activeTimer < timerCount - 1) {
    activeTimer = activeTimer + 1;
  } else {
    activeTimer = 0;
  }
  sprintf(timerStr, "Timer %d", activeTimer + 1);
}
