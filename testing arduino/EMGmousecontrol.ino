// EMG_V3.ino - Leonardo, five envelope inputs, no USB mouse actions.
// Serial Monitor: 115200 baud. C 1 R A S Q (send one at a time).
// AI-assisted prototype. Validate thresholds and timing before use.
#include <Mouse.h>
#include <Arduino.h>
#include <math.h>

void setup() {
    Serial.begin(115200);
    Mouse.begin();      // add this
    disarm();
    inCalibration = true;
}

const bool simulationMode = true;
const byte pins[5] = {A0, A1, A2, A3, A4};
const bool enabled[5] = {true, true, true, true, true};
const unsigned long sampleInterval = 10;
const int N = 300;
byte displayMode = 3;

int moveX = 0, moveY = 0;
bool clickCommand = false;
bool commandsReady = false;
bool lastClickState = false;

int value[5], thresholdOn[5], thresholdOff[5];
bool active[5], calibrated[5];
bool inCalibration = false;
int selected = -1;
char collecting = 0;
bool restDone = false, effortDone = false;
int countSamples = 0;
float meanValue = 0, m2 = 0, baseline = 0, effort = 0, noise = 0;
unsigned long lastSample = 0, startTime = 0, cycleStart = 0;
byte neutralCount = 0;
bool weakTest = false;

void disarm() {
  commandsReady = false;
  neutralCount = 0;
  moveX = moveY = 0;
  clickCommand = false;
  for (int i=0; i<5; i++) active[i] = false;
}

void saveCalibration() {
  float gap = effort - baseline;
  float minimumGap = max(20.0f, 6.0f * noise);
  if (gap < minimumGap) {
    calibrated[selected] = false;
    restDone = effortDone = false;
    Serial.println(F("FAIL: small gap. Repeat R then A."));
    return;
  }
  thresholdOn[selected] = round(baseline + 0.50f * gap);
  thresholdOff[selected] = round(baseline + 0.30f * gap);
  calibrated[selected] = true;
  Serial.print(F("Saved channel ")); Serial.print(selected+1);
  Serial.print(F(" ON=")); Serial.print(thresholdOn[selected]);
  Serial.print(F(" OFF=")); Serial.println(thresholdOff[selected]);
  Serial.println(F("Choose another channel or Q to exit."));
}

void handleCommand(char c) {
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c == 'C' || c == 'Q') {
    disarm();
    collecting = 0;
    selected = -1;
    restDone = effortDone = false;
    inCalibration = (c == 'C');
    cycleStart = millis();
    if (inCalibration) Serial.println(F("Select 1 Click, 2 Left, 3 Right, 4 Up, 5 Down."));
    else Serial.println(F("Exit. Only saved channels can respond. Wait for rest."));
    return;
  }
  if (!inCalibration) {
    if (c >= '1' && c <= '4') displayMode = c-'0';
    return;
  }
  if (collecting) return;
  if (c >= '1' && c <= '5') {
    selected = c-'1';
    restDone = effortDone = false;
    if (!enabled[selected]) {
      selected = -1;
      Serial.println(F("Disabled channel."));
      return;
    }
    Serial.print(F("Channel ")); Serial.println(selected+1);
    Serial.println(F("Relax, then send R."));
    return;
  }
  if (selected < 0) return;
  if (c == 'R' || (c == 'A' && restDone)) {
    if (c == 'R') {
      restDone = false;
      calibrated[selected] = false;
    }
    effortDone = false;
    collecting = c;
    countSamples = 0;
    meanValue = m2 = 0;
    startTime = millis();
    Serial.println(F("Recording 300 samples. Hold steady."));
  } else if (c == 'S' && restDone && effortDone) {
    saveCalibration();
  } else if (c == 'W' && simulationMode) {
    weakTest = !weakTest;
    restDone = effortDone = false;
    Serial.print(F("Weak simulation 1=on: ")); Serial.println(weakTest);
  } else if (c == 'S' || c == 'A') {
    Serial.println(F("Finish R, then A, then S."));
  }
}

void recordSample(int x) {
  countSamples++;
  float delta = x - meanValue;
  meanValue += delta / countSamples;
  m2 += delta * (x - meanValue);
  if (countSamples < N) return;
  if (collecting == 'R') {
    baseline = meanValue;
    noise = sqrt(m2 / N);
    restDone = true;
    Serial.print(F("Rest=")); Serial.print(baseline);
    Serial.print(F(" SD=")); Serial.println(noise);
    Serial.println(F("Contract steadily, then send A."));
  } else {
    effort = meanValue;
    effortDone = true;
    Serial.print(F("Active=")); Serial.println(effort);
    Serial.println(F("Relax. Send S to calculate and save."));
  }
  collecting = 0;
  Serial.print(F("Elapsed ms=")); Serial.println(millis()-startTime);
}

void simulateSignals(unsigned long now) {
  int t = ((now-cycleStart) % 20000UL) / 1000;
  for (int i=0; i<5; i++) {
    int base = 25 + 5*i;
    int gap = 360 - 30*i;
    int level = 0;
    if (inCalibration) {
      if (i == selected && collecting == 'A') level = weakTest ? 10 : gap;
    } else {
      if (t == 2+2*i) level = gap;
      if (t == 12 && (i == 2 || i == 3)) level = gap;
      if (t == 14 && (i == 1 || i == 2)) level = gap;
      if (t == 16 && i == 0) level = gap;
      if (t == 17 && i == 0) level = 145;
    }
    int jitter = (inCalibration ? countSamples : int((now/10)%5)) % 5 - 2;
    value[i] = base + level + jitter;
  }
}

void readSignals() {
  for (int i=0; i<5; i++) value[i] = enabled[i] ? analogRead(pins[i]) : 0;
}

void detectContraction() {
  bool any = false, neutral = true;
  for (int i=0; i<5; i++) {
    if (!enabled[i] || !calibrated[i]) {
      active[i] = false;
      continue;
    }
    any = true;
    if (value[i] >= thresholdOff[i]) neutral = false;
    if (value[i] > thresholdOn[i]) active[i] = true;
    if (value[i] < thresholdOff[i]) active[i] = false;
  }
  if (!commandsReady) {
    if (any && neutral) neutralCount++;
    else neutralCount = 0;
    if (neutralCount >= 10) commandsReady = true;
  }
}

void calculateMovement() {
  moveX = moveY = 0;
  clickCommand = false;
  if (!commandsReady || inCalibration) return;
  moveX = active[2] - active[1];
  moveY = active[4] - active[3];
  clickCommand = active[0];
}

void displayData(unsigned long now) {
  if (!Serial || Serial.availableForWrite() < 55) return;
  if (displayMode == 3) {
    Serial.print(F("MoveX:")); Serial.print(moveX);
    Serial.print(F("\tMoveY:")); Serial.print(moveY);
    Serial.print(F("\tClick:")); Serial.println(clickCommand);
    return;
  }
  if (displayMode == 4) {
    Serial.print(now);
    for (int i=0; i<5; i++) {
      Serial.print(','); Serial.print(value[i]);
    }
    Serial.print(','); Serial.print(moveX);
    Serial.print(','); Serial.print(moveY);
    Serial.print(','); Serial.print(clickCommand);
    Serial.print(','); Serial.println(commandsReady);
    return;
  }
  for (int i=0; i<5; i++) {
    if (i) Serial.print('\t');
    Serial.print(displayMode == 1 ? value[i] : int(active[i]));
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  disarm();
  inCalibration = true;
}

void loop() {
  while (Serial.available()) handleCommand(Serial.read());
  unsigned long now = millis();
  if (now-lastSample < sampleInterval) return;
  lastSample = now;
  if (inCalibration && !collecting) return;
  if (simulationMode) simulateSignals(now);
  else readSignals();
  if (inCalibration) {
    recordSample(value[selected]);
    return;
  }
  detectContraction();
  calculateMovement();
  // Integration point: call the team's mouse handler here only when
  // !simulationMode && commandsReady && physicalEnable.
  // Handle clickCommand on its rising edge only.
  if (!simulationMode && commandsReady) {

    // Scale movement speed
    Mouse.move(moveX * 5, moveY * 5);

    // Click only on rising edge
    if (clickCommand && !lastClickState) {
        Mouse.click(MOUSE_LEFT);
    }

    lastClickState = clickCommand;
  }
  displayData(now);
}

