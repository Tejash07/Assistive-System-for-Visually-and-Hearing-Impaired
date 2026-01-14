MASTER

/* Master: local ultrasonic -> local buzzer + vibration
   Sends code '0'..'3' to slave when local distance band changes.
   Pins adjustable at top.
*/

#include <SoftwareSerial.h>

#define M_TRIG_PIN 9
#define M_ECHO_PIN 10

#define M_US_BUZZER_PIN 7   // Master local buzzer pin (uses tone/noTone)
#define M_VIB_PIN 6         // Master local vibration motor pin (use MOSFET/transistor if needed)

SoftwareSerial BT(3, 2); // TX on D3, RX on D2 to HC-05

// Timing / pattern variables
unsigned long prevBeepMillis = 0;
bool masterBuzzerState = false;
int masterBeepInterval = -1; // -1 off, 0 continuous, >0 toggle ms

unsigned long prevVibMillis = 0;
bool masterVibState = false;
int masterVibInterval = -1;  // mirror beepInterval

const unsigned int BUZZ_FREQ = 2000; // Hz for tone()

char lastSentCode = '\xFF'; // force initial send

void setup() {
  Serial.begin(9600);
  BT.begin(38400);

  pinMode(M_TRIG_PIN, OUTPUT);
  pinMode(M_ECHO_PIN, INPUT);

  pinMode(M_US_BUZZER_PIN, OUTPUT);
  pinMode(M_VIB_PIN, OUTPUT);

  digitalWrite(M_US_BUZZER_PIN, LOW);
  digitalWrite(M_VIB_PIN, LOW);

  Serial.println("Master ready");
}

char bandFromDistance(int distance) {
  // returns '3','2','1','0' based on distance bands
  if (distance <= 50) return '3';        // closest -> continuous
  else if (distance <= 125) return '2';  // medium -> fast toggle
  else if (distance < 200) return '1';   // far -> slow toggle
  else return '0';                       // out of range -> off
}

void applyLocalBand(char code) {
  // sets masterBeepInterval & masterVibInterval based on code
  switch (code) {
    case '3':
      masterBeepInterval = 0;
      masterVibInterval = 0;
      Serial.println("Master local band 3 -> continuous");
      break;
    case '2':
      masterBeepInterval = 250;
      masterVibInterval = 250;
      Serial.println("Master local band 2 -> toggle 250ms");
      break;
    case '1':
      masterBeepInterval = 1000;
      masterVibInterval = 1000;
      Serial.println("Master local band 1 -> toggle 1000ms");
      break;
    default:
      masterBeepInterval = -1;
      masterVibInterval = -1;
      Serial.println("Master local band 0 -> off");
      break;
  }
}

void loop() {
  // --- Read local ultrasonic ---
  long duration = 0;
  int distance = 999;

  digitalWrite(M_TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(M_TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(M_TRIG_PIN, LOW);

  duration = pulseIn(M_ECHO_PIN, HIGH, 30000);
  if (duration != 0) distance = (int)(duration * 0.034 / 2.0);

  Serial.print("Master distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // decide local band and apply
  char localCode = bandFromDistance(distance);
  applyLocalBand(localCode);

  // send code to slave only when changed
  if (localCode != lastSentCode) {
    BT.println(localCode);
    Serial.print("Master sent code: ");
    Serial.println(localCode);
    lastSentCode = localCode;
  }

  // --- Non-blocking local buzzer control (tone/noTone) ---
  if (masterBeepInterval == 0) {
    if (!masterBuzzerState) {
      tone(M_US_BUZZER_PIN, BUZZ_FREQ);
      masterBuzzerState = true;
    }
  } else if (masterBeepInterval > 0) {
    unsigned long now = millis();
    if (now - prevBeepMillis >= (unsigned long)masterBeepInterval) {
      prevBeepMillis = now;
      masterBuzzerState = !masterBuzzerState;
      if (masterBuzzerState) tone(M_US_BUZZER_PIN, BUZZ_FREQ);
      else noTone(M_US_BUZZER_PIN);
    }
  } else {
    // off
    if (masterBuzzerState) {
      noTone(M_US_BUZZER_PIN);
      masterBuzzerState = false;
    }
  }

  // --- Non-blocking local vibration control ---
  if (masterVibInterval == 0) {
    digitalWrite(M_VIB_PIN, HIGH);
    masterVibState = true;
  } else if (masterVibInterval > 0) {
    unsigned long now = millis();
    if (now - prevVibMillis >= (unsigned long)masterVibInterval) {
      prevVibMillis = now;
      masterVibState = !masterVibState;
      digitalWrite(M_VIB_PIN, masterVibState);
    }
  } else {
    digitalWrite(M_VIB_PIN, LOW);
    masterVibState = false;
  }

  delay(150); // sensor spacing; adjust if needed
}