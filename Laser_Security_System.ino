/*
  LASER SECURITY SYSTEM
  Board: Arduino Uno
  Behaviour:
    - Laser continuously shines on the LDR.
    - When the laser beam is blocked, the buzzer sounds
      and all four LEDs turn ON.
    - When the beam returns, the alarm stops.

  LDR voltage divider wiring:
    5V ---- LDR ----+---- A0
                   |
                  10k ohm
                   |
                  GND

  Other connections:
    Buzzer +  -> D8
    Buzzer -  -> GND
    LED 1     -> D2 through 220 ohm resistor -> GND
    LED 2     -> D3 through 220 ohm resistor -> GND
    LED 3     -> D4 through 220 ohm resistor -> GND
    LED 4     -> D5 through 220 ohm resistor -> GND

  Important:
    - Connect the laser module to its rated supply and GND.
    - Make sure the laser is aimed directly at the LDR.
    - Do not point the laser into anyone's eyes.
    - This code assumes the LDR reading becomes LOWER when
      the beam is blocked, using the divider shown above.
*/

const int LDR_PIN = A0;
const int BUZZER_PIN = 8;

const int ledPins[] = {2, 3, 4, 5};
const int LED_COUNT = 4;

// The program measures the normal laser-light level at startup.
// If the beam is blocked during startup, restart with the beam clear.
int lightBaseline = 0;

// Trigger alarm when reading falls below this fraction of baseline.
// Increase 0.70 if the system is not detecting a blocked beam.
// Decrease 0.70 if the alarm triggers too easily.
const float BLOCK_THRESHOLD_RATIO = 0.70;

bool alarmActive = false;

int readLDR() {
  // Average several readings to reduce noise.
  long total = 0;
  for (int i = 0; i < 10; i++) {
    total += analogRead(LDR_PIN);
    delay(5);
  }
  return total / 10;
}

void setAlarm(bool active) {
  alarmActive = active;

  for (int i = 0; i < LED_COUNT; i++) {
    digitalWrite(ledPins[i], active ? HIGH : LOW);
  }

  if (active) {
    // Repeating audible alarm tone (suitable for a passive buzzer).
    tone(BUZZER_PIN, 2000);
  } else {
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(BUZZER_PIN, OUTPUT);
  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  noTone(BUZZER_PIN);

  Serial.println("Laser Security System");
  Serial.println("Keep the laser beam on the LDR. Calibrating...");

  // Average normal light readings for about 2 seconds.
  long total = 0;
  const int samples = 40;

  for (int i = 0; i < samples; i++) {
    total += readLDR();
    delay(40);
  }

  lightBaseline = total / samples;

  Serial.print("Normal LDR value: ");
  Serial.println(lightBaseline);
  Serial.println("System armed.");

  if (lightBaseline < 20) {
    Serial.println("WARNING: Very low light reading. Check laser alignment and wiring.");
  }
}

void loop() {
  int currentValue = readLDR();
  int threshold = (int)(lightBaseline * BLOCK_THRESHOLD_RATIO);

  Serial.print("LDR: ");
  Serial.print(currentValue);
  Serial.print(" | Threshold: ");
  Serial.println(threshold);

  // A small gap between trigger and reset values prevents rapid switching.
  if (!alarmActive && currentValue < threshold) {
    Serial.println("LASER BLOCKED! ALARM ON!");
    setAlarm(true);
  } 
  else if (alarmActive && currentValue > threshold + 30) {
    Serial.println("Laser beam restored. Alarm OFF.");
    setAlarm(false);
  }

  delay(50);
}
