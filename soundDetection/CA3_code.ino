
const int HALL_PIN = D2;


void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT);
  setupSoundDetection();
  setupDisplaySymbol();
}

void loop() {

  // read raw hall value (1 or 0 output)
  int hallValue = digitalRead(HALL_PIN);
  // Serial.println(hallValue);

  // If no magnetic field, start system
  if (hallValue == 0) {
    loopSoundDetection();
  }
}
