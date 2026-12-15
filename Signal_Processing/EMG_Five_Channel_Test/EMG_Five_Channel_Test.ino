// MPHY0010 Scenario 4 - Regaining Control
// Group 7
// EMG Signal Processing
// Version 2.0
// Five-channel simulation and signal detection test

// Test settings

bool simulationMode = true;

bool clickEnabled = true;
bool leftEnabled = true;
bool rightEnabled = true;
bool upEnabled = true;
bool downEnabled = true;

// Display modes
// 1 = ADC signals
// 2 = Muscle activation states
// 3 = Movement commands
// 4 = CSV data recording

int displayMode = 1;


// Arduino input pins

int clickPin = A0;
int leftPin = A1;
int rightPin = A2;
int upPin = A3;
int downPin = A4;


// Signal values

int clickSignal = 0;
int leftSignal = 0;
int rightSignal = 0;
int upSignal = 0;
int downSignal = 0;


// Temporary thresholds for simulation
// These values need to be calibrated using real EMG data

int clickOn = 180;
int clickOff = 100;

int leftOn = 180;
int leftOff = 100;

int rightOn = 180;
int rightOff = 100;

int upOn = 180;
int upOff = 100;

int downOn = 180;
int downOff = 100;


// Muscle activation states

bool clickActive = false;
bool leftActive = false;
bool rightActive = false;
bool upActive = false;
bool downActive = false;


// Outputs for mouse control

int moveX = 0;
int moveY = 0;

bool clickCommand = false;


// Sampling settings

unsigned long previousTime = 0;
unsigned long currentTime = 0;

const unsigned long sampleInterval = 10;


void setup() {

  Serial.begin(115200);

}


void loop() {

  currentTime = millis();

  if (currentTime - previousTime >= sampleInterval) {

    previousTime = currentTime;

    if (simulationMode == true) {

      simulateSignals();

    } else {

      readSignals();

    }

    detectContraction();

    calculateMovement();

    displayData();

  }

}


// Read EMG envelope signals from Arduino analogue inputs

void readSignals() {

  if (clickEnabled == true) {
    clickSignal = analogRead(clickPin);
  } else {
    clickSignal = 0;
  }

  if (leftEnabled == true) {
    leftSignal = analogRead(leftPin);
  } else {
    leftSignal = 0;
  }

  if (rightEnabled == true) {
    rightSignal = analogRead(rightPin);
  } else {
    rightSignal = 0;
  }

  if (upEnabled == true) {
    upSignal = analogRead(upPin);
  } else {
    upSignal = 0;
  }

  if (downEnabled == true) {
    downSignal = analogRead(downPin);
  } else {
    downSignal = 0;
  }

}


// Generate simulated EMG envelope signals
// The test repeats every 20 seconds

void simulateSignals() {

  unsigned long testTime = currentTime % 20000UL;

  // Simulated resting signals

  clickSignal = random(10, 31);
  leftSignal = random(10, 31);
  rightSignal = random(10, 31);
  upSignal = random(10, 31);
  downSignal = random(10, 31);

  // Click

  if (testTime >= 2000 && testTime < 3000) {
    clickSignal = random(250, 401);
  }

  // Left

  if (testTime >= 4000 && testTime < 5000) {
    leftSignal = random(250, 401);
  }

  // Right

  if (testTime >= 6000 && testTime < 7000) {
    rightSignal = random(250, 401);
  }

  // Up

  if (testTime >= 8000 && testTime < 9000) {
    upSignal = random(250, 401);
  }

  // Down

  if (testTime >= 10000 && testTime < 11000) {
    downSignal = random(250, 401);
  }

  // Diagonal movement: right and up

  if (testTime >= 12000 && testTime < 13000) {
    rightSignal = random(250, 401);
    upSignal = random(250, 401);
  }

  // Left and right conflict

  if (testTime >= 14000 && testTime < 15000) {
    leftSignal = random(250, 401);
    rightSignal = random(250, 401);
  }

  // Hysteresis test

  if (testTime >= 16000 && testTime < 17000) {
    clickSignal = 220;
  }

  if (testTime >= 17000 && testTime < 18000) {
    clickSignal = random(130, 171);
  }

  if (testTime >= 18000 && testTime < 19000) {
    clickSignal = 80;
  }

  // Disable unused channels

  if (clickEnabled == false) {
    clickSignal = 0;
  }

  if (leftEnabled == false) {
    leftSignal = 0;
  }

  if (rightEnabled == false) {
    rightSignal = 0;
  }

  if (upEnabled == false) {
    upSignal = 0;
  }

  if (downEnabled == false) {
    downSignal = 0;
  }

}


// Detect muscle contractions using hysteresis

void detectContraction() {

  // Click channel

  if (clickEnabled == false) {
    clickActive = false;
  } else if (clickSignal > clickOn) {
    clickActive = true;
  } else if (clickSignal < clickOff) {
    clickActive = false;
  }

  // Left channel

  if (leftEnabled == false) {
    leftActive = false;
  } else if (leftSignal > leftOn) {
    leftActive = true;
  } else if (leftSignal < leftOff) {
    leftActive = false;
  }

  // Right channel

  if (rightEnabled == false) {
    rightActive = false;
  } else if (rightSignal > rightOn) {
    rightActive = true;
  } else if (rightSignal < rightOff) {
    rightActive = false;
  }

  // Up channel

  if (upEnabled == false) {
    upActive = false;
  } else if (upSignal > upOn) {
    upActive = true;
  } else if (upSignal < upOff) {
    upActive = false;
  }

  // Down channel

  if (downEnabled == false) {
    downActive = false;
  } else if (downSignal > downOn) {
    downActive = true;
  } else if (downSignal < downOff) {
    downActive = false;
  }

}


// Calculate movement directions
// Opposite directions cancel each other

void calculateMovement() {

  moveX = 0;
  moveY = 0;

  // Horizontal movement

  if (leftActive == true && rightActive == false) {
    moveX = -1;
  }

  if (rightActive == true && leftActive == false) {
    moveX = 1;
  }

  // Vertical movement

  if (upActive == true && downActive == false) {
    moveY = -1;
  }

  if (downActive == true && upActive == false) {
    moveY = 1;
  }

  // Click state for the mouse control module

  clickCommand = clickActive;

}


// Display data using Serial Monitor or Serial Plotter

void displayData() {

  if (!Serial) {
    return;
  }

  // Mode 1: ADC signals

  if (displayMode == 1) {

    Serial.print("Click:");
    Serial.print(clickSignal);

    Serial.print("\tLeft:");
    Serial.print(leftSignal);

    Serial.print("\tRight:");
    Serial.print(rightSignal);

    Serial.print("\tUp:");
    Serial.print(upSignal);

    Serial.print("\tDown:");
    Serial.println(downSignal);

  }

  // Mode 2: Muscle activation states

  if (displayMode == 2) {

    Serial.print("Click:");
    Serial.print(clickActive);

    Serial.print("\tLeft:");
    Serial.print(leftActive);

    Serial.print("\tRight:");
    Serial.print(rightActive);

    Serial.print("\tUp:");
    Serial.print(upActive);

    Serial.print("\tDown:");
    Serial.println(downActive);

  }

  // Mode 3: Mouse movement commands

  if (displayMode == 3) {

    Serial.print("MoveX:");
    Serial.print(moveX);

    Serial.print("\tMoveY:");
    Serial.print(moveY);

    Serial.print("\tClick:");
    Serial.println(clickCommand);

  }

  // Mode 4: CSV data output

  if (displayMode == 4) {

    Serial.print(currentTime);
    Serial.print(",");

    Serial.print(clickSignal);
    Serial.print(",");

    Serial.print(leftSignal);
    Serial.print(",");

    Serial.print(rightSignal);
    Serial.print(",");

    Serial.print(upSignal);
    Serial.print(",");

    Serial.print(downSignal);
    Serial.print(",");

    Serial.print(clickActive);
    Serial.print(",");

    Serial.print(leftActive);
    Serial.print(",");

    Serial.print(rightActive);
    Serial.print(",");

    Serial.print(upActive);
    Serial.print(",");

    Serial.print(downActive);
    Serial.print(",");

    Serial.print(moveX);
    Serial.print(",");

    Serial.print(moveY);
    Serial.print(",");

    Serial.println(clickCommand);

  }

}
