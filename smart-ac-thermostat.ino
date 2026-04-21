#include <M5Unified.h>
#include <M5UnitENV.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <Adafruit_NeoPixel.h>

#define IR_LED_PIN 3
#define SLEEP_SECONDS 60
#define MINUTES_TO_KEEP_AC_WORKING_ON_IDEAL_TEMP 5
#define NUM_LEDS 1
#define MAX_BRIGHTNESS 50
#define TEMP_ON 29
#define TEMP_OFF 28

float temp, humi;
bool isAcOn = false;
int idealTempMinutesElapsed = 0;
SHT4X sht4x;
// AC 26deg, 30min
uint16_t IR_AC_ON[227] = {
  3088, 1600, 490, 1102, 486, 1100, 490, 358, 464, 356, 464, 334, 486, 1100, 490, 334,
  486, 334, 488, 1100, 490, 1100, 488, 332, 488, 1100, 490, 334, 488, 334, 488, 1100,
  490, 1100, 490, 334, 486, 1100, 490, 1100, 490, 332, 488, 356, 464, 1100, 490, 358,
  462, 334, 488, 1100, 490, 332, 488, 332, 486, 358, 464, 358, 464, 332, 488, 356,
  462, 334, 488, 334, 486, 332, 488, 334, 488, 330, 490, 332, 488, 332, 488, 334,
  488, 332, 488, 332, 488, 358, 462, 1100, 490, 1100, 490, 356, 464, 1100, 490, 356,
  464, 1100, 492, 1100, 488, 1100, 490, 332, 488, 332, 488, 332, 490, 356, 464, 332,
  488, 334, 486, 1100, 514, 310, 486, 1100, 488, 334, 510, 306, 490, 334, 488, 334,
  486, 334, 488, 1100, 490, 332, 488, 1100, 488, 332, 488, 332, 488, 358, 464, 334,
  486, 332, 488, 1100, 490, 1100, 490, 334, 486, 332, 512, 308, 512, 308, 512, 310,
  514, 308, 488, 332, 488, 334, 486, 332, 490, 332, 512, 308, 488, 334, 512, 306,
  512, 310, 488, 332, 488, 356, 488, 310, 510, 310, 488, 332, 512, 306, 514, 310,
  510, 308, 514, 308, 488, 1100, 490, 332, 512, 308, 510, 312, 512, 308, 512, 308,
  514, 1074, 514, 1076, 514, 1076, 514, 308, 512, 308, 514, 1074, 516, 308, 512,
  1074, 516, 308, 512
};

uint16_t IR_AC_OFF[227] = { 3092, 1600, 488, 1100, 488, 1098, 490, 332, 490, 332, 488, 356, 464, 1100, 490, 358, 462, 356, 466, 1098, 490, 1098, 492, 332, 488, 1100, 490, 330, 490, 356, 464, 1100, 490, 1100, 490, 332, 486, 1100, 490, 1100, 490, 356, 466, 332, 488, 1100, 488, 332, 488, 356, 464, 1098, 492, 332, 490, 334, 486, 334, 486, 332, 490, 330, 490, 332, 488, 358, 464, 334, 486, 332, 488, 332, 488, 356, 464, 356, 464, 334, 488, 356, 464, 356, 464, 332, 488, 334, 486, 332, 488, 334, 486, 332, 488, 1100, 490, 356, 464, 356, 464, 1098, 492, 1098, 490, 356, 464, 332, 488, 332, 490, 356, 464, 332, 490, 332, 488, 334, 488, 332, 488, 1100, 514, 308, 488, 332, 488, 332, 488, 334, 486, 356, 464, 332, 488, 334, 486, 334, 486, 356, 464, 334, 488, 332, 488, 332, 512, 332, 464, 356, 464, 356, 464, 332, 488, 356, 464, 332, 488, 330, 490, 356, 464, 356, 464, 334, 486, 356, 464, 356, 464, 332, 512, 310, 512, 308, 488, 332, 488, 332, 490, 332, 488, 358, 486, 308, 488, 332, 514, 308, 512, 308, 488, 332, 512, 308, 512, 308, 512, 1074, 514, 310, 512, 332, 464, 332, 488, 332, 512, 308, 514, 1074, 490, 356, 488, 1076, 516, 1074, 514, 1074, 514, 1074, 490, 1100, 516, 308, 512, 1074, 514 };  // TCL112AC

IRsend irsend(IR_LED_PIN);
Adafruit_NeoPixel strip(NUM_LEDS, 20, NEO_GRB + NEO_KHZ800);

void goSleep() {
  Serial.println("Going to sleep");

  delay(SLEEP_SECONDS * 1000);
}

// Convert string → RGB base color
uint32_t getColor(String color) {
  color.toUpperCase();

  if (color == "RED") return strip.Color(255, 0, 0);
  if (color == "GREEN") return strip.Color(0, 255, 0);
  if (color == "BLUE") return strip.Color(0, 0, 255);
  if (color == "WHITE") return strip.Color(255, 255, 255);

  return strip.Color(0, 0, 0);
}

void breatheColor(String color) {
  uint32_t baseColor = getColor(color);
  // extract RGB
  uint8_t r = (baseColor >> 16) & 0xFF;
  uint8_t g = (baseColor >> 8) & 0xFF;
  uint8_t b = baseColor & 0xFF;

  // Fade in
  for (int counter = 0; counter <= 3; counter++) {
    for (int i = 0; i <= MAX_BRIGHTNESS; i++) {
      float factor = (float)i / MAX_BRIGHTNESS;

      strip.setPixelColor(0,
                          strip.Color(r * factor, g * factor, b * factor));
      strip.show();

      delay(20);
    }

    // Fade out
    for (int i = MAX_BRIGHTNESS; i >= 0; i--) {
      float factor = (float)i / MAX_BRIGHTNESS;

      strip.setPixelColor(0, strip.Color(r * factor, g * factor, b * factor));
      strip.show();

      delay(20);
    }
  }
}

// ================= SETUP =================
void setup() {
  M5.begin();
  Serial.begin(115200);
  Serial.printf("Script setup");
  irsend.begin();
  pinMode(19, OUTPUT);
  digitalWrite(19, HIGH);
  strip.begin();
  strip.setBrightness(MAX_BRIGHTNESS);
  strip.show();

  if (!sht4x.begin(&Wire, 0x44, 2, 1, 400000U)) {
    Serial.println("SHT40 sensor not found");
    goSleep();
  }

  delay(200);
}

// ================= LOOP =================
void loop() {
  sht4x.update();
  temp = sht4x.cTemp;
  humi = sht4x.humidity;

  Serial.printf("Temp: %.2f C\n", temp);
  Serial.printf("Humi: %.2f %%\n", humi);

  delay(500);

  // ================= LOGIC =================
  if (temp < TEMP_OFF && isAcOn) {
    Serial.println("Temp < 30 → Turning AC OFF");
    irsend.sendRaw(IR_AC_OFF, 227, 38);
    breatheColor("BLUE");
    isAcOn = false;
    idealTempMinutesElapsed = 0;
  } else if (temp > TEMP_ON && !isAcOn){
    Serial.println("Temp > 31 → Turning AC ON");
    irsend.sendRaw(IR_AC_ON, 227, 38);
    breatheColor("RED");
    isAcOn = true;
    idealTempMinutesElapsed = 0;
  } else {
    Serial.println("Idle temperature");
    idealTempMinutesElapsed++;

    if(idealTempMinutesElapsed >= MINUTES_TO_KEEP_AC_WORKING_ON_IDEAL_TEMP && isAcOn) {
      idealTempMinutesElapsed = 0;
      irsend.sendRaw(IR_AC_OFF, 227, 38);
      isAcOn = false;
    }

    Serial.printf("Idle temperature minutes elapsed count: %d\n", idealTempMinutesElapsed);
    breatheColor("GREEN");
  }

  goSleep();
}
