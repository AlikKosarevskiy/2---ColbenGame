#include <Adafruit_NeoPixel.h>

#define LED_PIN 6
#define BUTTON_PIN 2
#define NUM_MATRICES 5
#define LEDS_PER_MATRIX 6
#define NUM_LEDS (NUM_MATRICES * LEDS_PER_MATRIX)

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// --- переменные для пульсации ---
int brightness = 50;
int pulseDirection = 1;
unsigned long lastPulseUpdate = 0;
const int pulseSpeed = 13;

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  strip.begin();
  strip.show();
  strip.setBrightness(brightness);
  randomSeed(analogRead(0));
}

void loop() {
  int buttonState = digitalRead(BUTTON_PIN);

  // антидребезг
  if (buttonState == LOW && (millis() - lastDebounceTime) > debounceDelay) {
    lastDebounceTime = millis();
    if (!buttonPressed) {
      buttonPressed = true;
      animateMatrices();
    }
  }

  if (buttonState == HIGH) {
    buttonPressed = false;
  }

  // эффект дыхания
  if (!buttonPressed) {
    pulseEffect();
  }
}

// --- Эффект пульсации зелёного цвета ---
void pulseEffect() {
  unsigned long now = millis();
  if (now - lastPulseUpdate > pulseSpeed) {
    lastPulseUpdate = now;
    brightness += pulseDirection;

    if (brightness >= 100) pulseDirection = -1;
    if (brightness <= 36)  pulseDirection = 1;

    strip.setBrightness(brightness);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(0, 255, 0));
    }
    strip.show();
  }
}

// --- Основная анимация с учётом отпускания кнопки ---
void animateMatrices() {
  while (true) {  // бесконечный цикл до выхода вручную
    if (digitalRead(BUTTON_PIN) == HIGH) {
      return; // если кнопку отпустили до старта — ничего не делаем
    }

    unsigned long startTime = millis();
    unsigned long duration = random(5000, 6001); // 5–6 секунд
    bool forward = true;
    int lastMatrix = 0;

    while (millis() - startTime < duration) {
      unsigned long elapsed = millis() - startTime;
      unsigned long remaining = duration - elapsed;

      int baseDelay = 100;
      int currentDelay;

      // ускорение под конец
      if (remaining > 2000) {
        currentDelay = baseDelay;
      } else {
        float progress = (2000 - remaining) / 2000.0;
        currentDelay = baseDelay - (int)(progress * (baseDelay - 20));
      }

      // если кнопку отпустили — мигаем красным
      if (digitalRead(BUTTON_PIN) == HIGH) {
        bool pressedAgain = blinkAllMatrices(5);
        if (pressedAgain) {
          // кнопка нажата снова — начать заново
          strip.clear();
          strip.show();
          delay(100);
          continue; // заново запустить animateMatrices (начинаем с нового таймера)
        } else {
          // кнопку не нажали — выйти в режим пульсации
          strip.clear();
          strip.show();
          return;
        }
      }

      // основной бег по матрицам
      if (forward) {
        for (int m = 0; m < NUM_MATRICES - 1; m++) {
          if (millis() - startTime >= duration) break;
          if (digitalRead(BUTTON_PIN) == HIGH) break;

          lightMatrix(m, 0, 255, 0);
          delay(currentDelay);
          clearMatrix(m);
          lastMatrix = m;
        }
      } else {
        for (int m = NUM_MATRICES - 1; m >= 1; m--) {
          if (millis() - startTime >= duration) break;
          if (digitalRead(BUTTON_PIN) == HIGH) break;

          lightMatrix(m, 0, 255, 0);
          delay(currentDelay);
          clearMatrix(m);
          lastMatrix = m;
        }
      }
      forward = !forward;
    }

    // мигание зелёным в конце
    unsigned long blinkStart = millis();
    while (millis() - blinkStart < 3000) {
      lightMatrix(lastMatrix, 0, 255, 0);
      delay(200);
      clearMatrix(lastMatrix);
      delay(200);
    }

    strip.clear();
    strip.show();
    return;
  }
}



// --- Мигаем всеми матрицами N раз ---
// возвращает true, если кнопку нажали во время мигания
bool blinkAllMatrices(int times) {
  for (int t = 0; t < times; t++) {
    // если кнопку нажали — прекращаем мигание и сигнализируем
    if (digitalRead(BUTTON_PIN) == LOW) {
      return true;  // кнопка нажата снова
    }

    // зажечь все красным
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(255, 0, 0));
    }
    strip.show();
    delay(200);

    // если кнопку нажали во время задержки
    if (digitalRead(BUTTON_PIN) == LOW) {
      return true;
    }

    // потушить
    strip.clear();
    strip.show();
    delay(200);
  }

  return false; // не нажали
}

// --- Зажечь матрицу определённым цветом ---
void lightMatrix(int m, uint8_t r, uint8_t g, uint8_t b) {
  int startIndex = m * LEDS_PER_MATRIX;
  int endIndex = startIndex + LEDS_PER_MATRIX;
  for (int i = startIndex; i < endIndex; i++) {
    strip.setPixelColor(i, strip.Color(r, g, b));
  }
  strip.show();
}

// --- Погасить одну матрицу ---
void clearMatrix(int m) {
  int startIndex = m * LEDS_PER_MATRIX;
  int endIndex = startIndex + LEDS_PER_MATRIX;
  for (int i = startIndex; i < endIndex; i++) {
    strip.setPixelColor(i, 0);
  }
  strip.show();
}
