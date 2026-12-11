/**
 * DIYmall ESP32-C5 Mini v1.0 — Pinout Finder
 *
 * Safely probes all exposed ESP32-C5 GPIOs over USB Serial (115200 baud) to
 * identify unknown onboard pins:
 *   1. Onboard Switch / BOOT Button (active-LOW or active-HIGH)
 *   2. Onboard Blue LED (active-HIGH, active-LOW, or WS2812 RGB)
 *   3. Optional RF Antenna Switch pin (e.g. suspected GPIO26) via Wi-Fi RSSI delta
 *
 * SAFETY: Explicitly skips USB D-/D+ (GPIO13, GPIO14) and Flash/PSRAM
 *         (GPIO15..GPIO22) so USB Serial never drops and flash never crashes.
 */

#include <WiFi.h>
#include "driver/gpio.h"

// Candidate GPIOs on ESP32-C5 (0..28, excluding USB 13-14 and Flash/PSRAM 15-22)
static const int CANDIDATE_PINS[] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
  23, 24, 25, 26, 27, 28
};
static const int NUM_CANDIDATES = sizeof(CANDIDATE_PINS) / sizeof(CANDIDATE_PINS[0]);

enum FinderMode {
  MODE_WATCH_INPUTS,
  MODE_AUTO_LED,
  MODE_MANUAL_LED
};

FinderMode currentMode = MODE_WATCH_INPUTS;
bool usePullDown = false;
int lastState[NUM_CANDIDATES];
int ledIdx = 0;
unsigned long lastLedStepMs = 0;
uint8_t ledPhase = 0; // 0=HIGH, 1=LOW, 2=WS2812

bool isValidInput(int pin) {
  return GPIO_IS_VALID_GPIO((gpio_num_t)pin);
}

bool isValidOutput(int pin) {
  return GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)pin);
}

void setAllInputs() {
  uint8_t mode = usePullDown ? INPUT_PULLDOWN : INPUT_PULLUP;
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    int pin = CANDIDATE_PINS[i];
    if (!isValidInput(pin)) {
      lastState[i] = -1;
      continue;
    }
    pinMode(pin, mode);
    lastState[i] = digitalRead(pin);
  }
}

void printHelp() {
  Serial.println("\n================ DIYmall ESP32-C5 Pinout Finder ================");
  Serial.println("Commands (115200 baud, newline-terminated):");
  Serial.println("  s       - Switch/Button Watcher (INPUT_PULLUP, press button!)");
  Serial.println("  d       - Switch/Button Watcher (INPUT_PULLDOWN, active-HIGH)");
  Serial.println("  a       - Auto-cycle all safe GPIOs to find Blue/RGB LED");
  Serial.println("  l       - Manual LED step mode (use 'n' next / 'p' prev)");
  Serial.println("  n / p   - Next / Previous GPIO in manual LED mode");
  Serial.println("  t <pin> - Toggle a specific GPIO (HIGH -> LOW -> WS2812 -> OFF)");
  Serial.println("  w <pin> - Test RF Antenna Switch <pin> (LOW vs HIGH Wi-Fi RSSI)");
  Serial.println("  i       - Print current state of all safe candidate GPIOs");
  Serial.println("  h       - Show this help menu");
  Serial.println("================================================================\n");
}

void printPinStates() {
  Serial.printf("\n[GPIO Snapshot (%s)]\n", usePullDown ? "INPUT_PULLDOWN" : "INPUT_PULLUP");
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    int pin = CANDIDATE_PINS[i];
    if (!isValidInput(pin)) continue;
    int v = digitalRead(pin);
    Serial.printf("  GPIO%-2d = %s%s\n", pin, v == HIGH ? "HIGH" : "LOW ",
                  (!usePullDown && v == LOW) || (usePullDown && v == HIGH) ? "  <-- ACTIVE!" : "");
  }
  Serial.println();
}

void testSinglePinOutput(int pin) {
  if (!isValidOutput(pin)) {
    Serial.printf("[SKIP] GPIO%d is not a valid output pin.\n", pin);
    return;
  }
  Serial.printf("\n>>> Testing GPIO%d:\n", pin);

  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);
  Serial.printf("  [GPIO%d] = HIGH (watch for active-HIGH blue LED)...\n", pin);
  delay(700);

  digitalWrite(pin, LOW);
  Serial.printf("  [GPIO%d] = LOW  (watch for active-LOW  blue LED)...\n", pin);
  delay(700);

  Serial.printf("  [GPIO%d] = WS2812 Blue pulse...\n", pin);
  rgbLedWrite(pin, 0, 0, 48);
  delay(700);
  rgbLedWrite(pin, 0, 0, 0);

  // Restore to safe input mode
  pinMode(pin, usePullDown ? INPUT_PULLDOWN : INPUT_PULLUP);
}

void testAntennaSwitch(int pin) {
  if (!isValidOutput(pin)) {
    Serial.printf("[ERROR] GPIO%d is not a valid output pin.\n", pin);
    return;
  }
  Serial.printf("\n[RF Antenna Switch Test on GPIO%d]\n", pin);
  WiFi.mode(WIFI_STA);
  WiFi.setBandMode(WIFI_BAND_MODE_AUTO);
  WiFi.disconnect();
  delay(100);

  pinMode(pin, OUTPUT);

  for (int state = 0; state <= 1; state++) {
    digitalWrite(pin, state);
    delay(50);
    int n = WiFi.scanNetworks(false, true, false, 120);
    int sumRssi = 0;
    int bestRssi = -120;
    for (int i = 0; i < n; i++) {
      int r = WiFi.RSSI(i);
      sumRssi += r;
      if (r > bestRssi) bestRssi = r;
    }
    float avgRssi = n > 0 ? (float)sumRssi / n : -120.0f;
    Serial.printf("  GPIO%d = %-4s -> APs: %2d | Best RSSI: %4d dBm | Avg RSSI: %5.1f dBm\n",
                  pin, state ? "HIGH" : "LOW", n, bestRssi, avgRssi);
    WiFi.scanDelete();
  }

  pinMode(pin, usePullDown ? INPUT_PULLDOWN : INPUT_PULLUP);
  Serial.println("If one state shows significantly better RSSI/APs, that GPIO is your RF switch!\n");
}

void stepAutoLed() {
  if (millis() - lastLedStepMs < 650) return;
  lastLedStepMs = millis();

  int pin = CANDIDATE_PINS[ledIdx];
  if (!isValidOutput(pin)) {
    ledIdx = (ledIdx + 1) % NUM_CANDIDATES;
    ledPhase = 0;
    return;
  }

  if (ledPhase == 0) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
    Serial.printf("[LED SCAN] GPIO%-2d -> HIGH\n", pin);
    ledPhase = 1;
  } else if (ledPhase == 1) {
    digitalWrite(pin, LOW);
    Serial.printf("[LED SCAN] GPIO%-2d -> LOW\n", pin);
    ledPhase = 2;
  } else if (ledPhase == 2) {
    rgbLedWrite(pin, 0, 0, 48);
    Serial.printf("[LED SCAN] GPIO%-2d -> WS2812 Blue\n", pin);
    ledPhase = 3;
  } else {
    rgbLedWrite(pin, 0, 0, 0);
    pinMode(pin, usePullDown ? INPUT_PULLDOWN : INPUT_PULLUP);
    ledPhase = 0;
    ledIdx = (ledIdx + 1) % NUM_CANDIDATES;
  }
}

void watchInputs() {
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    int pin = CANDIDATE_PINS[i];
    if (!isValidInput(pin) || lastState[i] < 0) continue;
    int v = digitalRead(pin);
    if (v != lastState[i]) {
      lastState[i] = v;
      Serial.printf(">>> [INPUT CHANGE] GPIO%-2d went %s (%s)\n",
                    pin,
                    v == LOW ? "LOW " : "HIGH",
                    v == LOW ? "PRESSED if active-low" : "RELEASED / active-high");
    }
  }
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  char c = tolower(cmd.charAt(0));
  if (c == 'h') {
    printHelp();
  } else if (c == 's') {
    usePullDown = false;
    currentMode = MODE_WATCH_INPUTS;
    setAllInputs();
    Serial.println("[MODE] Watching all safe GPIOs (INPUT_PULLUP). Press onboard switch now!");
    printPinStates();
  } else if (c == 'd') {
    usePullDown = true;
    currentMode = MODE_WATCH_INPUTS;
    setAllInputs();
    Serial.println("[MODE] Watching all safe GPIOs (INPUT_PULLDOWN). Press onboard switch now!");
    printPinStates();
  } else if (c == 'a') {
    setAllInputs();
    ledIdx = 0;
    ledPhase = 0;
    lastLedStepMs = 0;
    currentMode = MODE_AUTO_LED;
    Serial.println("[MODE] Auto-cycling all safe GPIOs for Blue/RGB LED. Watch the board!");
  } else if (c == 'l') {
    setAllInputs();
    ledIdx = 0;
    currentMode = MODE_MANUAL_LED;
    Serial.println("[MODE] Manual LED step mode. Send 'n' (next) or 'p' (prev).");
    testSinglePinOutput(CANDIDATE_PINS[ledIdx]);
  } else if (c == 'n') {
    currentMode = MODE_MANUAL_LED;
    ledIdx = (ledIdx + 1) % NUM_CANDIDATES;
    testSinglePinOutput(CANDIDATE_PINS[ledIdx]);
  } else if (c == 'p') {
    currentMode = MODE_MANUAL_LED;
    ledIdx = (ledIdx - 1 + NUM_CANDIDATES) % NUM_CANDIDATES;
    testSinglePinOutput(CANDIDATE_PINS[ledIdx]);
  } else if (c == 't') {
    int pin = cmd.substring(1).toInt();
    testSinglePinOutput(pin);
  } else if (c == 'w') {
    int pin = cmd.substring(1).toInt();
    testAntennaSwitch(pin);
  } else if (c == 'i') {
    printPinStates();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  printHelp();
  setAllInputs();
  Serial.println("[READY] Started in Switch/Button Watcher mode (INPUT_PULLUP).");
  Serial.println("Press your onboard switch/BOOT button to see its GPIO, or send 'a' to scan LEDs.");
  printPinStates();
}

void loop() {
  handleSerial();
  if (currentMode == MODE_WATCH_INPUTS) {
    watchInputs();
    delay(10);
  } else if (currentMode == MODE_AUTO_LED) {
    stepAutoLed();
  } else {
    delay(10);
  }
}
