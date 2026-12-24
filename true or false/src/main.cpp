#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pins (match diagram.json)
const int BTN_TRUE  = 18;  // green button
const int BTN_FALSE = 19;  // red button
const int LED_GREEN = 25;
const int LED_RED   = 26;
const int BUZZER    = 27;

struct Question {
  const char* line1;  // max 16 characters
  const char* line2;  // max 16 characters
  bool answer;
};

Question questions[] = {
  {"The Sun is a",     "star.",            true},
  {"Water boils at",   "50 C (sea level)", false},
  {"A byte has",       "8 bits.",          true},
  {"Sharks are",       "mammals.",         false},
  {"ESP32 has",        "built-in WiFi.",   true},
  {"Spiders have",     "six legs.",        false},
  {"Bandung is in",    "West Java.",       true},
  {"HTML is a prog-",  "ramming language", false},
  {"Light is faster",  "than sound.",      true},
  {"The Pacific is",   "smallest ocean.",  false}
};

const int TOTAL = sizeof(questions) / sizeof(questions[0]);
const int ROUNDS = 5;
int order[TOTAL];

void showText(const char* a, const char* b) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(a);
  lcd.setCursor(0, 1);
  lcd.print(b);
}

void beep(int freq, int duration) {
  long halfPeriod = 500000L / freq;            // microseconds
  long cycles = (long)freq * duration / 1000;

  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(BUZZER, LOW);
    delayMicroseconds(halfPeriod);
  }
  delay(30);
}

// Waits for a press and release. Returns true for green, false for red.
bool waitForButton() {
  while (true) {
    int pin = 0;
    if (digitalRead(BTN_TRUE) == LOW) pin = BTN_TRUE;
    else if (digitalRead(BTN_FALSE) == LOW) pin = BTN_FALSE;

    if (pin != 0) {
      delay(30);  // debounce
      while (digitalRead(pin) == LOW) delay(10);
      delay(30);
      return pin == BTN_TRUE;
    }
    delay(10);
  }
}

void shuffleQuestions() {
  for (int i = 0; i < TOTAL; i++) order[i] = i;
  for (int i = TOTAL - 1; i > 0; i--) {
    int j = random(i + 1);
    int temp = order[i];
    order[i] = order[j];
    order[j] = temp;
  }
}

void correctAnswer(int score) {
  digitalWrite(LED_GREEN, HIGH);
  char buf[17];
  snprintf(buf, sizeof(buf), "Score: %d", score);
  showText("Correct!", buf);
  beep(1000, 120);
  beep(1500, 200);
  delay(1000);
  digitalWrite(LED_GREEN, LOW);
}

void wrongAnswer(int score) {
  digitalWrite(LED_RED, HIGH);
  char buf[17];
  snprintf(buf, sizeof(buf), "Score: %d", score);
  showText("Wrong!", buf);
  beep(300, 500);
  delay(1000);
  digitalWrite(LED_RED, LOW);
}

void playGame() {
  int score = 0;
  shuffleQuestions();

  for (int i = 0; i < ROUNDS; i++) {
    Question q = questions[order[i]];

    char title[17];
    snprintf(title, sizeof(title), "Question %d/%d", i + 1, ROUNDS);
    showText(title, "G=True  R=False");
    delay(1500);

    showText(q.line1, q.line2);
    bool choice = waitForButton();

    if (choice == q.answer) {
      score++;
      correctAnswer(score);
    } else {
      wrongAnswer(score);
    }
  }

  char result[17];
  snprintf(result, sizeof(result), "Final: %d/%d", score, ROUNDS);
  showText(result, score >= 3 ? "Great job!" : "Try again!");
  beep(800, 150);
  beep(1000, 150);
  beep(1300, 300);
  delay(3000);
}

void setup() {
  pinMode(BTN_TRUE, INPUT_PULLUP);
  pinMode(BTN_FALSE, INPUT_PULLUP);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
}

void loop() {
  showText("True or False?", "Press any button");
  waitForButton();
  playGame();
}