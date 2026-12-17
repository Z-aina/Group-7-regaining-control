// Group 7 - Leonardo A0 click demo. AI-assisted test sketch.
// L or H: relax for 2 s. Test one contraction and release.
// M: USB clicks for 60 s. X: monitor only. Keep Serial Monitor open.
#include <Arduino.h>
#include <Mouse.h>

const float vrefMV = 5000.0f; // nominal
const unsigned long pairMS = 500;
int buf[80], pos = 0, filled = 0;
long total = 0;
float base = 0, level = 0, margin = 20, low = 0, high = 0;
int countOK = 0, nRest = 0;
bool calibrating = false, ready = false, active = false;
bool armed = false, tested = false, pending = false;
unsigned long due, lastClick, armedAt, reportAt, missed;

void stopMouse() {
  armed = false;
  pending = false;
  countOK = 0;
  digitalWrite(LED_BUILTIN, LOW);
}

void rest(float threshold) {
  stopMouse();
  ready = tested = active = false;
  calibrating = true;
  margin = threshold;
  base = 0;
  low = 6000;
  high = 0;
  pos = filled = nRest = 0;
  total = missed = 0;
  for (int i=0; i<80; i++) buf[i]=0;
  Serial.println(F("Relax 2 s"));
  due = micros()+500;
}

void command(char c) {
  if (c=='L' || c=='l') rest(4);
  if (c=='H' || c=='h') rest(20);
  if (c=='X' || c=='x') {
    stopMouse();
    Serial.println(F("USB OFF"));
  }
  if (c=='M' || c=='m') {
    if (!ready || !tested || active || countOK || level>=base+margin/2) {
      Serial.println(F("Need calibration, test and release"));
      return;
    }
    pending = false;
    armed = true;
    armedAt = millis();
    digitalWrite(LED_BUILTIN,HIGH);
    Serial.println(F("USB ON 60 s"));
  }
}

void calibrate() {
  nRest++;
  base += (level-base)/nRest;
  if (level<low) low=level;
  if (level>high) high=level;
  if (nRest<3921) return;
  calibrating=false;
  Serial.print(F("Rest mV=")); Serial.print(base);
  Serial.print(F(" range=")); Serial.println(high-low);
  // Near-zero baseline allowed for monitoring. Require a real test before M.
  if (base>150 || high-low>margin || missed>100) {
    Serial.println(F("Unstable rest or timing. Repeat L/H"));
    return;
  }
  ready=true;
  reportAt=millis();
  Serial.println(F("TEST ONLY. Contract then relax"));
}

void clickEvent(unsigned long now) {
  bool second=pending;
  unsigned long gap=now-lastClick;
  lastClick=now;
  pending=!second;
  // Check USB only at an event, never on every sample.
  if (armed && !Serial) {
    stopMouse();
    return;
  }
  if (armed) Mouse.click(MOUSE_LEFT);
  Serial.print(armed ? F("USB ") : F("TEST "));
  Serial.print(second ? F("SECOND gap_ms=") : F("CLICK t_ms="));
  Serial.println(second ? gap : now);
}

void detect(unsigned long now) {
  if (pending && now-lastClick>pairMS) {
    pending=false;
    if (!active) countOK=0;
  }
  float delta=level-base;
  if (active) {
    if (delta<margin/2) countOK++;
    else countOK=0;
    if (countOK>=120) {  // 60 ms release
      active=false;
      tested=true;
      countOK=0;
      Serial.println(F("RELEASE"));
    }
    return;
  }
  float threshold=pending ? margin*0.75f : margin;
  int required=pending ? 80 : 200; // 40 or 100 ms
  if (delta>threshold) countOK++;
  else countOK=0;
  if (countOK>=required) {
    active=true;
    countOK=0;
    clickEvent(now);
  } else if (delta<margin/2) {
    base+=delta/10000.0f;  // slow baseline tracking, about 5 s
  }
}

void setup() {
  pinMode(LED_BUILTIN,OUTPUT);
  stopMouse();
  Serial.begin(115200);
  Mouse.begin();
}

void loop() {
  if (Serial.available()>0) command(Serial.read());
  unsigned long now=millis();
  if (armed && now-armedAt>=60000UL) {
    stopMouse();
    Serial.println(F("USB OFF timeout"));
  }
  if (!ready && !calibrating) return;
  unsigned long us=micros();
  if ((long)(us-due)<0) return;
  if (us-due>=500) {
    missed+=(us-due)/500;
    due=us;
  }
  due+=500;
  int raw=analogRead(A0);
  total-=buf[pos];
  buf[pos]=raw;
  total+=raw;
  pos=(pos+1)%80;
  if (filled<80) filled++;
  if (filled<80) return;
  level=total*(vrefMV/81920.0f);
  if (calibrating) {
    calibrate();
    return;
  }
  detect(now);
  if (now-reportAt>=250 && Serial.availableForWrite()>=48) {
    reportAt=now;
    Serial.print(F("mV=")); Serial.print(level,1);
    Serial.print(F(" base=")); Serial.print(base,1);
    Serial.print(F(" missed=")); Serial.println(missed);
  }
}
