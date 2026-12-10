#define BLYNK_TEMPLATE_ID "TMPL4Fpfn1n4m"
#define BLYNK_TEMPLATE_NAME "CA3 - XIAO ESP32S3"
#define BLYNK_AUTH_TOKEN "KFBrsbq9kixuN1RGPty-U2Vazzk-SxrZ"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32_SSL.h>

#include "grove_two_rgb_led_matrix.h"


char ssid[] = "Kate ";
char pass[] = "matthew0033";

const int HALL_PIN = D2;

extern bool ledRunning;
bool soundDetectionEnabled = true;
int previousListeningStatus = -1;

GroveTwoRGBLedMatrixClass matrix;

BLYNK_CONNECTED() {
  Serial.println("Connected to Blynk");
  Blynk.syncVirtual(V0);
  previousListeningStatus = -1;
}

// Remote sound detection toggle button
BLYNK_WRITE(V0) {
  soundDetectionEnabled = (param.asInt() == 1);

  if (soundDetectionEnabled) {
    Serial.println("System enabled");
  } else {
    Serial.println("System disabled");
    matrix.stopDisplay();
    ledRunning = false;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT);

  setupSoundDetection();
  setupDisplaySymbol();

  // Start wifi connection without waiting
  WiFi.begin(ssid, pass);

  // configure Blynk without blocking
  Blynk.config(BLYNK_AUTH_TOKEN);
}

void loop() {
  Blynk.run();
  // read raw hall value (1 or 0 output)
  int hallValue = digitalRead(HALL_PIN);
  bool listening = (hallValue == 1 && soundDetectionEnabled);

  if(Blynk.connected() && listening != previousListeningStatus) {
    if (listening) {
      Blynk.virtualWrite(V1, "Listening...");
    } else {
      Blynk.virtualWrite(V1, "Not listening");
    }
    previousListeningStatus = listening;
  }

  // If no magnetic field, start system
  if (listening) {
    loopSoundDetection();
    updateDisplaySymbols();
  } else {
    if (ledRunning) {
      matrix.stopDisplay();
      ledRunning = false;
    }
  }
}
