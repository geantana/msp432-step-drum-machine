/*
  MSP432 + Educational BoosterPack MKII + Breadboard
  4-channel, 16-step drum machine

  System overview:
  - A 4x4 button matrix toggles sequencer steps.
  - Two cascaded 74HC595 shift registers drive 16 LEDs.
  - BoosterPack Button One changes the selected drum channel.
  - BoosterPack Button Two toggles play/stop.
  - The BoosterPack buzzer generates the drum voices.

  Shift register pins:
  74HC595 DATA  -> 27
  74HC595 CLOCK -> 28
  74HC595 LATCH -> 29

  Matrix pins:
  R1 -> 6, R2 -> 8, R3 -> 9, R4 -> 10
  C1 -> 11, C2 -> 12, C3 -> 18, C4 -> 19

  BoosterPack pins:
  B1 -> 33, B2 -> 32, Buzzer -> 40
*/

#include <SPI.h>
#include <Screen_HX8353E.h>

Screen_HX8353E screen;

const int BOOSTER_B1 = 33;
const int BOOSTER_B2 = 32;
const int BUZZER = 40;
const int JOY_Y = 26;

const int LED_DATA = 27;
const int LED_CLOCK = 28;
const int LED_LATCH = 29;

int selectedChannel = 0;
int currentStep = 0;
int bpm = 120;
bool playing = true;

uint16_t patternKick = 0;
uint16_t patternSnare = 0;
uint16_t patternHat = 0;
uint16_t patternOpenHat = 0;

int lastMatrix = -1;
bool matrixWasPressed = false;
bool b1WasPressed = false;
bool b2WasPressed = false;

unsigned long lastStepMs = 0;
unsigned long lastJoyMs = 0;

void writeLeds(uint16_t value) {
  byte lowByte = value & 0xFF;
  byte highByte = (value >> 8) & 0xFF;

  digitalWrite(LED_LATCH, LOW);

  for (int bitIndex = 7; bitIndex >= 0; bitIndex--) {
    digitalWrite(LED_CLOCK, LOW);
    digitalWrite(LED_DATA, (highByte & (1 << bitIndex)) ? HIGH : LOW);
    digitalWrite(LED_CLOCK, HIGH);
  }

  for (int bitIndex = 7; bitIndex >= 0; bitIndex--) {
    digitalWrite(LED_CLOCK, LOW);
    digitalWrite(LED_DATA, (lowByte & (1 << bitIndex)) ? HIGH : LOW);
    digitalWrite(LED_CLOCK, HIGH);
  }

  digitalWrite(LED_CLOCK, LOW);
  digitalWrite(LED_LATCH, HIGH);
  digitalWrite(LED_LATCH, LOW);
}

uint16_t getPatternForChannel(int ch) {
  if (ch == 0) return patternKick;
  if (ch == 1) return patternSnare;
  if (ch == 2) return patternHat;
  return patternOpenHat;
}

uint16_t getSelectedPattern() {
  return getPatternForChannel(selectedChannel);
}

void setSelectedPattern(uint16_t value) {
  if (selectedChannel == 0) patternKick = value;
  else if (selectedChannel == 1) patternSnare = value;
  else if (selectedChannel == 2) patternHat = value;
  else patternOpenHat = value;
}

const char *channelName() {
  if (selectedChannel == 0) return "KICK";
  if (selectedChannel == 1) return "SNARE";
  if (selectedChannel == 2) return "HAT";
  return "OPEN";
}

void drawScreen() {
  screen.clear(blackColour);

  screen.setFontSize(0);
  String status = playing ? "PLAY" : "STOP";
  String topLine = status + String(" BPM ") + String(bpm);
  screen.gText(2, 2, topLine, playing ? greenColour : redColour, blackColour);

  String channelLine = String(selectedChannel + 1) + " " + channelName();
  screen.gText(2, 14, channelLine, yellowColour, blackColour);

  const char *labels[4] = {"K", "S", "H", "O"};
  for (int ch = 0; ch < 4; ch++) {
    String row = "";
    row += (ch == selectedChannel) ? ">" : " ";
    row += labels[ch];
    row += " ";

    uint16_t p = getPatternForChannel(ch);
    for (int st = 0; st < 16; st++) {
      row += (p & (1 << st)) ? "x" : ".";
    }

    screen.gText(2, 34 + ch * 18, row, ch == selectedChannel ? yellowColour : whiteColour, blackColour);
  }
}

unsigned long stepDurationMs() {
  return 60000UL / (unsigned long)bpm / 4UL;
}

void updateStepLeds() {
  uint16_t shown = getSelectedPattern();

  // The cursor is visual only; it does not change the sound pattern.
  if (playing) {
    shown |= (1 << currentStep);
  }

  writeLeds(shown);
}

bool channelHasStep(int ch, int step) {
  return (getPatternForChannel(ch) & (1 << step)) != 0;
}

void playDrum(int ch) {
  if (ch == 0) {
    tone(BUZZER, 170, 38);
  } else if (ch == 1) {
    tone(BUZZER, 450, 45);
  } else if (ch == 2) {
    tone(BUZZER, 1400, 10);
  } else {
    tone(BUZZER, 1100, 28);
  }
}

void playStepSounds(int step) {
  bool first = true;

  for (int ch = 0; ch < 4; ch++) {
    if (channelHasStep(ch, step)) {
      if (!first) {
        delay(18);
      }
      playDrum(ch);
      first = false;
    }
  }
}

int scanMatrix() {
  int matrix = -1;

  digitalWrite(6, HIGH);
  digitalWrite(8, HIGH);
  digitalWrite(9, HIGH);
  digitalWrite(10, HIGH);

  digitalWrite(6, LOW);
  delayMicroseconds(100);
  if (digitalRead(11) == LOW) matrix = 1;
  else if (digitalRead(12) == LOW) matrix = 2;
  else if (digitalRead(18) == LOW) matrix = 3;
  else if (digitalRead(19) == LOW) matrix = 4;
  digitalWrite(6, HIGH);

  if (matrix == -1) {
    digitalWrite(8, LOW);
    delayMicroseconds(100);
    if (digitalRead(11) == LOW) matrix = 5;
    else if (digitalRead(12) == LOW) matrix = 6;
    else if (digitalRead(18) == LOW) matrix = 7;
    else if (digitalRead(19) == LOW) matrix = 8;
    digitalWrite(8, HIGH);
  }

  if (matrix == -1) {
    digitalWrite(9, LOW);
    delayMicroseconds(100);
    if (digitalRead(11) == LOW) matrix = 9;
    else if (digitalRead(12) == LOW) matrix = 10;
    else if (digitalRead(18) == LOW) matrix = 11;
    else if (digitalRead(19) == LOW) matrix = 12;
    digitalWrite(9, HIGH);
  }

  if (matrix == -1) {
    digitalWrite(10, LOW);
    delayMicroseconds(100);
    if (digitalRead(11) == LOW) matrix = 13;
    else if (digitalRead(12) == LOW) matrix = 14;
    else if (digitalRead(18) == LOW) matrix = 15;
    else if (digitalRead(19) == LOW) matrix = 16;
    digitalWrite(10, HIGH);
  }

  return matrix;
}

void setup() {
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);

  pinMode(BOOSTER_B1, INPUT_PULLUP);
  pinMode(BOOSTER_B2, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  pinMode(LED_DATA, OUTPUT);
  pinMode(LED_CLOCK, OUTPUT);
  pinMode(LED_LATCH, OUTPUT);
  writeLeds(0x0000);

  pinMode(6, OUTPUT);
  pinMode(8, OUTPUT);
  pinMode(9, OUTPUT);
  pinMode(10, OUTPUT);

  digitalWrite(6, HIGH);
  digitalWrite(8, HIGH);
  digitalWrite(9, HIGH);
  digitalWrite(10, HIGH);

  pinMode(11, INPUT_PULLUP);
  pinMode(12, INPUT_PULLUP);
  pinMode(18, INPUT_PULLUP);
  pinMode(19, INPUT_PULLUP);

  Serial.begin(9600);
  delay(500);

  screen.begin();
  screen.setOrientation(1);
  screen.clear(blackColour);

  Serial.println("MSP432 Drum Machine started");
  Serial.println("Matrix=step, B1=channel, B2=play/stop");
  Serial.print("Channel: ");
  Serial.println(channelName());

  for (int i = 0; i < 3; i++) {
    digitalWrite(RED_LED, HIGH);
    delay(100);
    digitalWrite(RED_LED, LOW);
    delay(100);
  }

  updateStepLeds();
  drawScreen();
  lastStepMs = millis();
}

void loop() {
  int b1 = digitalRead(BOOSTER_B1);
  int b2 = digitalRead(BOOSTER_B2);
  int matrix = scanMatrix();
  unsigned long now = millis();

  digitalWrite(GREEN_LED, b1 == LOW ? HIGH : LOW);
  digitalWrite(BLUE_LED, b2 == LOW ? HIGH : LOW);
  digitalWrite(RED_LED, matrix == -1 ? LOW : HIGH);

  if (b1 == LOW && !b1WasPressed) {
    b1WasPressed = true;
    selectedChannel++;
    if (selectedChannel >= 4) selectedChannel = 0;

    Serial.print("Channel: ");
    Serial.println(channelName());
    playDrum(selectedChannel);
    updateStepLeds();
    drawScreen();
  }

  if (b1 == HIGH) {
    b1WasPressed = false;
  }

  if (b2 == LOW && !b2WasPressed) {
    b2WasPressed = true;
    playing = !playing;

    Serial.println(playing ? "PLAY" : "STOP");
    tone(BUZZER, playing ? 900 : 250, 80);
    updateStepLeds();
    drawScreen();
  }

  if (b2 == HIGH) {
    b2WasPressed = false;
  }

  if (matrix == -1) {
    matrixWasPressed = false;
    lastMatrix = -1;
  } else if (!matrixWasPressed || matrix != lastMatrix) {
    matrixWasPressed = true;
    lastMatrix = matrix;

    uint16_t p = getSelectedPattern();
    p ^= (1 << (matrix - 1));
    setSelectedPattern(p);

    Serial.print("Toggle step ");
    Serial.print(matrix);
    Serial.print(" channel ");
    Serial.print(channelName());
    Serial.print(" pattern=0b");
    Serial.println(getSelectedPattern(), BIN);

    playDrum(selectedChannel);
    updateStepLeds();
    drawScreen();
  }

  if (now - lastJoyMs > 180) {
    int joyY = analogRead(JOY_Y);
    if (joyY > 750 && bpm < 200) {
      bpm += 5;
      lastJoyMs = now;
      Serial.print("BPM: ");
      Serial.println(bpm);
      drawScreen();
    } else if (joyY < 250 && bpm > 60) {
      bpm -= 5;
      lastJoyMs = now;
      Serial.print("BPM: ");
      Serial.println(bpm);
      drawScreen();
    }
  }

  if (playing && now - lastStepMs >= stepDurationMs()) {
    lastStepMs = now;
    currentStep++;
    if (currentStep >= 16) currentStep = 0;

    bool any = false;
    Serial.print("STEP ");
    Serial.print(currentStep + 1);
    Serial.print(": ");

    for (int ch = 0; ch < 4; ch++) {
      if (channelHasStep(ch, currentStep)) {
        if (ch == 0) Serial.print("KICK ");
        else if (ch == 1) Serial.print("SNARE ");
        else if (ch == 2) Serial.print("HAT ");
        else Serial.print("OPEN ");
        any = true;
      }
    }

    if (!any) Serial.print("-");
    Serial.println();

    if (any) {
      playStepSounds(currentStep);
    }

    updateStepLeds();
  }

  delay(20);
}
