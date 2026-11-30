// Temporary EKM014 pump test. Nothing runs at boot; send RUN over USB serial.
// ESP32-S3 GPIO mapping confirmed by user: GPIO1/21/41/42 -> IN1/IN2/IN3/IN4.
const uint8_t PUMP_PINS[] = {1, 21, 41, 42};
const uint8_t PUMP_COUNT = sizeof(PUMP_PINS) / sizeof(PUMP_PINS[0]);
const unsigned long RUN_MS = 10000;
const unsigned long SPEED_STEP_MS = 5000;
const unsigned long CHANGEOVER_MS = 1000;
const uint32_t PWM_FREQUENCY = 20000;
const uint8_t PWM_RESOLUTION = 8;
const uint8_t SPEED_LEVELS[] = {100, 50, 25};

bool running = false;
uint8_t currentPump = 0;
uint8_t finalPump = PUMP_COUNT - 1;
unsigned long pumpStartedAt = 0;
unsigned long changeoverStartedAt = 0;
bool inChangeover = false;
bool speedTest = false;
uint8_t speedStep = 0;

void allOff() {
  for (uint8_t i = 0; i < PUMP_COUNT; ++i) ledcWrite(PUMP_PINS[i], 0);
}

void startPump(uint8_t index, uint8_t percent) {
  allOff();
  currentPump = index;
  uint32_t duty = (uint32_t(percent) * 255 + 50) / 100;
  ledcWrite(PUMP_PINS[currentPump], duty);
  pumpStartedAt = millis();
  if (speedTest) {
    Serial.printf("CH%u ON at %u%% PWM for 5 seconds\n", currentPump + 1, percent);
  } else {
    Serial.printf("CH%u ON at 100%% for 10 seconds\n", currentPump + 1);
  }
}

void setup() {
  // Preload LOW before changing pin mode to avoid an unintended pulse.
  for (uint8_t i = 0; i < PUMP_COUNT; ++i) {
    digitalWrite(PUMP_PINS[i], LOW);
    if (!ledcAttach(PUMP_PINS[i], PWM_FREQUENCY, PWM_RESOLUTION)) {
      Serial.printf("PWM attach failed for GPIO%u\n", PUMP_PINS[i]);
    }
    ledcWrite(PUMP_PINS[i], 0);
  }
  Serial.begin(115200);
  unsigned long waitStart = millis();
  while (!Serial && millis() - waitStart < 3000) delay(10);
  allOff();
  Serial.println("Pump test ready. All outputs OFF. RUN=CH1-CH4 10s each; P1-P4=one channel 10s at 100%; SPEED2=CH2 at 100%, 50%, 25% for 5s each; STOP aborts.");
}

void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toUpperCase();
    if (command == "STOP") {
      running = false;
      inChangeover = false;
      speedTest = false;
      allOff();
      Serial.println("STOP received. All outputs OFF.");
    } else if (command == "RUN" && !running) {
      running = true;
      inChangeover = false;
      speedTest = false;
      finalPump = PUMP_COUNT - 1;
      Serial.println("Starting sequential test.");
      startPump(0, 100);
    } else if (command == "RUN") {
      Serial.println("Test already running; use STOP to abort.");
    } else if (command == "SPEED2" && !running) {
      running = true;
      inChangeover = false;
      speedTest = true;
      speedStep = 0;
      currentPump = 1;
      Serial.println("Starting CH2 speed test: 100%, 50%, then 25% PWM.");
      startPump(currentPump, SPEED_LEVELS[speedStep]);
    } else if (command == "SPEED2") {
      Serial.println("Test already running; use STOP to abort.");
    } else if (command.length() == 2 && command[0] == 'P' && command[1] >= '1' && command[1] <= '4' && !running) {
      currentPump = command[1] - '1';
      finalPump = currentPump;
      running = true;
      inChangeover = false;
      speedTest = false;
      Serial.println("Starting single-channel test.");
      startPump(currentPump, 100);
    } else if (command.length() == 2 && command[0] == 'P' && command[1] >= '1' && command[1] <= '4') {
      Serial.println("Test already running; use STOP to abort.");
    }
  }

  unsigned long activeDuration = speedTest ? SPEED_STEP_MS : RUN_MS;
  if (running && !inChangeover && millis() - pumpStartedAt >= activeDuration) {
    allOff();
    if (speedTest) {
      Serial.printf("CH2 at %u%% OFF\n", SPEED_LEVELS[speedStep]);
      if (speedStep + 1 < sizeof(SPEED_LEVELS)) {
        ++speedStep;
        inChangeover = true;
        changeoverStartedAt = millis();
        Serial.println("All outputs OFF for 1 second before next speed.");
      } else {
        running = false;
        speedTest = false;
        Serial.println("Speed test complete. All outputs OFF.");
      }
    } else if (currentPump >= finalPump) {
      running = false;
      Serial.printf("CH%u OFF\n", currentPump + 1);
      Serial.println("Test complete. All outputs OFF.");
    } else {
      Serial.printf("CH%u OFF\n", currentPump + 1);
      ++currentPump;
      inChangeover = true;
      changeoverStartedAt = millis();
      Serial.printf("All outputs OFF for 1 second before CH%u\n", currentPump + 1);
    }
  }

  if (running && inChangeover && millis() - changeoverStartedAt >= CHANGEOVER_MS) {
    inChangeover = false;
    if (speedTest) startPump(1, SPEED_LEVELS[speedStep]);
    else startPump(currentPump, 100);
  }
}
