#define BLYNK_PRINT Serial

#include "secrets.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32_SSL.h>
#include "grove_two_rgb_led_matrix.h"

// Wi-Fi credentials
char ssid[] = WIFI_SSID;
char pass[] = WIFI_PASSWORD;

const int HALL_PIN = D2;

// System state variables
extern bool ledRunning;
bool soundDetectionEnabled = true;
int previousListeningStatus = -1;

// RGB LED matrix instance
GroveTwoRGBLedMatrixClass matrix;

BLYNK_CONNECTED() {
  Serial.println("Connected to Blynk");
  Blynk.syncVirtual(V0);
  previousListeningStatus = -1;
}

// Receive the user's sound detection preference from Blynk
BLYNK_WRITE(V0) {
  soundDetectionEnabled = (param.asInt() == 1);

  if (soundDetectionEnabled) {
    Serial.println("Sound detection enabled");
  } else {
    Serial.println("Sound detection disabled");
  }
}

// Initialise hardware, sound detection and networking
void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT);

  setupSoundDetection();
  setupDisplaySymbol();

  // Start wifi connection without waiting
  WiFi.begin(ssid, pass);

  // Configure Blynk without blocking
  // System can work locally without a wifi connection
  Blynk.config(BLYNK_AUTH_TOKEN);
}

void loop() {
  Blynk.run();
  // read raw hall value (1 or 0 output)
  int hallValue = digitalRead(HALL_PIN);

  // Listen only when headphoens are removed from stand and sound detection is enabled on Blynk
  bool listening = (hallValue == 1 && soundDetectionEnabled);

  // Update Blynk when listening status changes
  if (Blynk.connected() && listening != previousListeningStatus) {
    if (listening) {
      Blynk.virtualWrite(V1, "Listening...");
    } else {
      Blynk.virtualWrite(V1, "Not listening");
    }
    previousListeningStatus = listening;
  }

  // If no magnetic field, start system
  if (listening) {
    updateDisplaySymbols();
    loopSoundDetection();
  } else if (ledRunning) {
    matrix.stopDisplay();
    ledRunning = false;
  }
}