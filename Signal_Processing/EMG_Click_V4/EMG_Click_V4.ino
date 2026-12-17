// Group 7 | Leonardo | AI-assisted single-channel test
// A0: conditioned TP6 only. Serial Monitor 115200.
// R = rest calibration, M = enable USB clicks, X = monitor only.
// No movement. One contraction sends ONE click, even in a pair.
#include <Arduino.h>
#include <Mouse.h>

const float referenceMV = 5000.0f;  // nominal, check on your board
const int windowSize = 80;         // 40 ms at 2000 samples/s
const int firstSamples = 200;      // 100 ms
const int secondSamples = 80;      // 40 ms
const int releaseSamples = 120;    // 60 ms
const float firstMV = 20.0f;
const float secondMV = 15.0f;
const float releaseMV = 10.0f;
const unsigned long pairMS = 500;

int samples[windowSize];
int pos = 0, filled = 0;
long total = 0;
float level = 0, baseline = 0;
float restSum = 0, restMin = 0, restMax = 0;
int restCount = 0, above = 0, below = 0;
bool calibrating = false, commandsReady = false;
bool clickCommand = false, lastClickState = false;
bool mouseEnabled = false, waitingSecond = false;
unsigned long lastClick = 0, nextSample = 0, lastReport = 0;
unsigned long missed = 0;

void monitorOnly() {
  mouseEnabled = false;
  waitingSecond = false;
  digitalWrite(LED_BUILTIN, LOW);
}

void startRest() {
  monitorOnly();
  commandsReady = false;
  calibrating = true;
  clickCommand = lastClickState = false;
  above = below = restCount = 0;
  restSum = 0;
  restMin = 6000;
  restMax = 0;
  for (int i=0; i<windowSize; i++) samples[i]=0;
  pos = filled = 0;
  total = 0;
  missed = 0;
  Serial.println(F("Relax for 2 seconds"));
  nextSample = micros() + 500;
}

void calibrate() {
  restSum += level;
  if (level < restMin) restMin = level;
  if (level > restMax) restMax = level;
  restCount++;
  if (restCount < 3921) return;  // 4000 samples including window fill
  baseline = restSum / restCount;
  calibrating = false;
  // Provisional checks for a flat, unstable or overlarge rest signal.
  if (baseline < 1 || baseline > 150 || restMax-restMin > 20) {
    Serial.println(F("Rest failed. Check input and send R again"));
    return;
  }
  commandsReady = true;
  Serial.println(F("READY: monitor only. M enables clicks, X stops"));
}

void detectContraction(unsigned long now) {
  if (waitingSecond && now-lastClick > pairMS) {
    waitingSecond = false;
    above = 0;
  }
  float delta = level - baseline;
  if (clickCommand) {
    if (delta < releaseMV) below++;
    else below = 0;
    if (below >= releaseSamples) {
      clickCommand = false;
      below = 0;
    }
    return;
  }
  float threshold = waitingSecond ? secondMV : firstMV;
  int needed = waitingSecond ? secondSamples : firstSamples;
  if (delta > threshold) {
    above++;
    if (above >= needed) {
      clickCommand = true;
      above = 0;
    }
  } else {
    above = 0;
    baseline += delta / 2000.0f;  // EMA, about 1 s at 2 kHz
  }
}

void handleClick(unsigned long now) {
  if (clickCommand && !lastClickState) {
    bool pair = waitingSecond;
    waitingSecond = !pair;
    unsigned long gap = now - lastClick;
    lastClick = now;
    if (mouseEnabled && Serial) Mouse.click(MOUSE_LEFT);
    if (Serial) {
      Serial.print(mouseEnabled ? F("USB ") : F("TEST "));
      Serial.print(pair ? F("SECOND dt_ms=") : F("CLICK t_ms="));
      Serial.println(pair ? gap : now);
    }
  }
  lastClickState = clickCommand;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  monitorOnly();
  Serial.begin(115200);
  Mouse.begin();
}

void loop() {
  if (!Serial && mouseEnabled) monitorOnly();
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 'r' || c == 'R') startRest();
    if (c == 'x' || c == 'X') {
      monitorOnly();
      Serial.println(F("Monitor only"));
    }
    if (c == 'm' || c == 'M') {
      if (commandsReady && !clickCommand && above == 0 && level < baseline + releaseMV) {
        waitingSecond = false;
        mouseEnabled = true;
        digitalWrite(LED_BUILTIN, HIGH);
        Serial.println(F("USB ON. X stops"));
      } else Serial.println(F("Not ready. Relax or send R"));
    }
  }
  if (!calibrating && !commandsReady) return;
  unsigned long us = micros();
  if ((long)(us - nextSample) < 0) return;
  if (us - nextSample >= 500) {
    missed += (us-nextSample)/500;
    nextSample = us;
  }
  nextSample += 500;
  int raw = analogRead(A0);
  total -= samples[pos];
  samples[pos] = raw;
  total += raw;
  pos = (pos + 1) % windowSize;
  if (filled < windowSize) filled++;
  if (filled < windowSize) return;
  level = total * (referenceMV / (1024.0f * windowSize));
  if (calibrating) {
    calibrate();
    return;
  }
  unsigned long now = millis();
  detectContraction(now);
  handleClick(now);
  if (Serial && now-lastReport >= 250 && Serial.availableForWrite() >= 48) {
    lastReport = now;
    Serial.print(F("mV=")); Serial.print(level,1);
    Serial.print(F(" base=")); Serial.print(baseline,1);
    Serial.print(F(" missed=")); Serial.println(missed);
  }
}

