// Use 27 for ESP32-C5-WIFI6-KIT, ESP32-C5-Zero, MINI-KIT, and Pico
// Use 8  for ESP32-C5-LCD-1.47
#define RGB_PIN 27
#define BRIGHTNESS 40 // Keep between 20-60; WS2812 LEDs are very bright at 255

void setup() {
  Serial.begin(115200);
  // Turn LED off at boot
  rgbLedWrite(RGB_PIN, 0, 0, 0);
}

void loop() {
  Serial.println("Red");
  rgbLedWrite(RGB_PIN, BRIGHTNESS, 0, 0);
  delay(600);

  Serial.println("Green");
  rgbLedWrite(RGB_PIN, 0, BRIGHTNESS, 0);
  delay(600);

  Serial.println("Blue");
  rgbLedWrite(RGB_PIN, 0, 0, BRIGHTNESS);
  delay(600);

  Serial.println("Off");
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  delay(600);
}
