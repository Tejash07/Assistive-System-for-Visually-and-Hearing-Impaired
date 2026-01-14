SLAVE

/* Slave: accepts master codes via BT but also can use local ultrasonic sensor
   Local sensor (if present) has priority for local outputs.
   Pins adjustable at top.
*/

#include <SoftwareSerial.h>

#define S_TRIG_PIN 9
#define S_ECHO_PIN 10

#define S_US_BUZZER_PIN 7   // Slave local buzzer (tone/noTone)
#define S_VIB_PIN 6         // Slave local vibration

SoftwareSerial BT(3, 2);   // TX on D3, RX on D2 (HC-05)

const unsigned int BUZZ_FREQ = 2000;

bool vibFromBT = false;   // manual force ON
bool vibFromLocal = false; // local ultrasonic requests vibration
bool manualBuzzerOn = false; // manual BT buzzer (separate pin if you use it)

unsigned long prevBeepMillis = 0;
bool buzzerState = false;
int beepInterval = -1;

unsigned long prevVibMillis = 0;
bool vibStateLocal = false;
int vibInterval = -1;

// track last master code (apply only when local is idle)
char lastMasterCode = '\xFF';

// local band helper
char bandFromDistance(int distance) {
  if (distance <= 50) return '3';
  else if (distance <= 125) return '2';
  else if (distance < 200) return '1';
  else return '0';
}

void applyBandToLocal(char code) {
  switch (code) {
    case '3':
      beepInterval = 0;
      vibInterval = 0;
      vibFromLocal = true;
      Serial.println("Slave local band 3 -> continuous");
      break;
    case '2':
      beepInterval = 250;
      vibInterval = 250;
      vibFromLocal = true;
      Serial.println("Slave local band 2 -> toggle 250ms");
      break;
    case '1':
      beepInterval = 1000;
      vibInterval = 1000;
      vibFromLocal = true;
      Serial.println("Slave local band 1 -> toggle 1000ms");
      break;
    default:
      beepInterval = -1;
      vibInterval = -1;
      vibFromLocal = false;
      Serial.println("Slave local band 0 -> off");
      break;
  }
}

void applyMasterCode(char code) {
  // apply only if local sensor not requesting (we will call this when local idle)
  switch (code) {
    case '3':
      beepInterval = 0;
      vibInterval = 0;
      vibFromLocal = true; // treat as request (but will be overruled if real local sensor is present)
      Serial.println("Applied master code 3");
      break;
    case '2':
      beepInterval = 250;
      vibInterval = 250;
      vibFromLocal = true;
      Serial.println("Applied master code 2");
      break;
    case '1':
      beepInterval = 1000;
      vibInterval = 1000;
      vibFromLocal = true;
      Serial.println("Applied master code 1");
      break;
    default:
      beepInterval = -1;
      vibInterval = -1;
      vibFromLocal = false;
      Serial.println("Applied master code 0");
      break;
  }
}

void setup() {
  Serial.begin(9600);
  BT.begin(38400);

  pinMode(S_TRIG_PIN, OUTPUT);
  pinMode(S_ECHO_PIN, INPUT);
  pinMode(S_US_BUZZER_PIN, OUTPUT);
  pinMode(S_VIB_PIN, OUTPUT);

  digitalWrite(S_US_BUZZER_PIN, LOW);
  digitalWrite(S_VIB_PIN, LOW);

  Serial.println("Slave ready");
}

void loop() {
  // --- Handle incoming Bluetooth (master codes or manual commands) ---
  while (BT.available()) {
    char r = BT.read();
    if (r == '\r' || r == '\n') continue;
    Serial.print("BT recv: ");
    Serial.println(r);

    if (r >= '0' && r <= '3') {
      // store master code; will be applied if no local sensor request
      lastMasterCode = r;
      Serial.print("Master code received: ");
      Serial.println(lastMasterCode);
    }
    else if (r == 'B') {
      manualBuzzerOn = true; digitalWrite(S_US_BUZZER_PIN, HIGH); Serial.println("Manual buzzer ON");
    }
    else if (r == 'b') {
      manualBuzzerOn = false; noTone(S_US_BUZZER_PIN); Serial.println("Manual buzzer OFF");
    }
    else if (r == 'V') {
      vibFromBT = true; digitalWrite(S_VIB_PIN, HIGH); Serial.println("Manual vib FORCED ON");
    }
    else if (r == 'v') {
      vibFromBT = false; if (!vibFromLocal) digitalWrite(S_VIB_PIN, LOW); Serial.println("Manual vib released/OFF");
    }
    else {
      Serial.println("Unknown BT cmd");
    }
  }

  // --- Read local ultrasonic (slave) ---
  long duration = 0;
  int distance = 999;

  digitalWrite(S_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(S_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(S_TRIG_PIN, LOW);

  duration = pulseIn(S_ECHO_PIN, HIGH, 30000);
  if (duration != 0) distance = (int)(duration * 0.034 / 2.0);

  Serial.print("Slave distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Determine local band
  char localCode = bandFromDistance(distance);

  // If local is NOT out-of-range (i.e., local wants control), apply local band.
  // If local is out-of-range (band '0') AND we have a lastMasterCode, apply it.
  if (localCode != '0') {
    applyBandToLocal(localCode);
  } else {
    // local idle: if we have a master code, apply it; else make sure off
    if (lastMasterCode >= '0' && lastMasterCode <= '3') {
      applyMasterCode(lastMasterCode);
    } else {
      // nothing: turn off
      beepInterval = -1;
      vibInterval = -1;
      vibFromLocal = false;
    }
  }

  // --- Non-blocking buzzer (tone/noTone) ---
  if (manualBuzzerOn) {
    // manual has priority for simple ON
    tone(S_US_BUZZER_PIN, BUZZ_FREQ);
  } else {
    if (beepInterval == 0) {
      if (!buzzerState) { tone(S_US_BUZZER_PIN, BUZZ_FREQ); buzzerState = true; }
    } else if (beepInterval > 0) {
      unsigned long now = millis();
      if (now - prevBeepMillis >= (unsigned long)beepInterval) {
        prevBeepMillis = now;
        buzzerState = !buzzerState;
        if (buzzerState) tone(S_US_BUZZER_PIN, BUZZ_FREQ);
        else noTone(S_US_BUZZER_PIN);
      }
    } else { // off
      if (buzzerState) { noTone(S_US_BUZZER_PIN); buzzerState = false; }
      else noTone(S_US_BUZZER_PIN);
    }
  }

  // --- Non-blocking vibration ---
  // Priority: vibFromBT (manual) > vibFromLocal (local or master applied via vibFromLocal)
  if (vibFromBT) {
    digitalWrite(S_VIB_PIN, HIGH);
  } else {
    if (vibInterval == 0) {
      digitalWrite(S_VIB_PIN, HIGH);
      vibStateLocal = true;
    } else if (vibInterval > 0) {
      unsigned long now = millis();
      if (now - prevVibMillis >= (unsigned long)vibInterval) {
        prevVibMillis = now;
        vibStateLocal = !vibStateLocal;
        digitalWrite(S_VIB_PIN, vibStateLocal);
      }
    } else {
      digitalWrite(S_VIB_PIN, LOW);
      vibStateLocal = false;
    }
  }

  delay(120); // adjust sensor sampling rate
}