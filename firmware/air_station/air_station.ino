/*
 * air_station — oda-içi ortam istasyonu MVP (Arduino Uno)
 *
 * Varsayımlar: DHT11, DS1307 RTC, I2C LCD adresi 0x27, aktif buzzer
 * Non-blocking millis() zamanlama; loop() içinde delay() yok.
 */

#include <Wire.h>
#include <RTClib.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ---------- Donanım varsayımları / pinler ----------
#define DHTPIN          2
#define DHTTYPE         DHT11   // DHT22 ise DHT22 yazın

#define PIN_ALARM_LED   3
#define PIN_BUZZER      4
#define PIN_RELAY       5

#define PIN_LM35        A0
#define PIN_LDR         A1
#define PIN_WATER       A2

#define LCD_ADDR        0x27
#define LCD_COLS        16
#define LCD_ROWS        2

// 1 yapıp bir kez yükleyin (derleme zamanını RTC'ye yazar), sonra 0 yapıp tekrar yükleyin
#define SET_RTC_ON_FLASH 0

// ---------- Örnekleme aralıkları (ms) ----------
const unsigned long ANALOG_MS = 500;
const unsigned long DHT_MS    = 3000;
const unsigned long LCD_MS    = 1500;
const unsigned long LOG_MS    = 2000;

// ---------- Alarm eşikleri (istediğiniz gibi değiştirin) ----------
const float TEMP_HI_C   = 30.0;
const float TEMP_LO_C   = 10.0;
const float HUM_HI_PCT  = 70.0;
const int   WATER_HI    = 400;   // ham ADC; kuru/ıslak ölçüp kalibre edin

// Alarm bitleri: bit0 tempHi, bit1 tempLo, bit2 humHi, bit3 waterHi
const uint8_t ALARM_TEMP_HI  = (1 << 0);
const uint8_t ALARM_TEMP_LO  = (1 << 1);
const uint8_t ALARM_HUM_HI   = (1 << 2);
const uint8_t ALARM_WATER_HI = (1 << 3);

struct Samples {
  float lm35C;
  float dhtC;
  float hum;
  int ldr;
  int water;
  bool dhtOk;
};

DHT dht(DHTPIN, DHTTYPE);
RTC_DS1307 rtc;
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

Samples samples = {0, 0, 0, 0, 0, false};
uint8_t alarmBits = 0;

unsigned long lastAnalog = 0;
unsigned long lastDht    = 0;
unsigned long lastLcd    = 0;
unsigned long lastLog    = 0;
uint8_t lcdPage = 0;

void setup() {
  pinMode(PIN_ALARM_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_ALARM_LED, LOW);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_RELAY, LOW);

  Serial.begin(9600);
  dht.begin();

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("air_station MVP"));
  lcd.setCursor(0, 1);
  lcd.print(F("Basliyor..."));

  if (!rtc.begin()) {
    lcd.clear();
    lcd.print(F("RTC yok!"));
    Serial.println(F("HATA: RTC bulunamadi (DS1307?)."));
  } else {
#if SET_RTC_ON_FLASH
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    Serial.println(F("RTC saati derleme zamanina ayarlandi."));
#endif
    if (!rtc.isrunning()) {
      Serial.println(F("UYARI: RTC durmus; SET_RTC_ON_FLASH=1 ile ayarlayin."));
    }
  }

  Serial.println(F("ts,temp_lm35_c,temp_dht_c,hum_pct,ldr,water,alarm"));

  unsigned long now = millis();
  lastAnalog = now;
  lastDht = now;
  lastLcd = now;
  lastLog = now;

  readAnalogSensors();
  readDhtSensor();
  evaluateAlarms();
  applyAlarmOutputs();
  updateLcd();
}

void loop() {
  unsigned long now = millis();

  if (now - lastAnalog >= ANALOG_MS) {
    lastAnalog = now;
    readAnalogSensors();
  }

  if (now - lastDht >= DHT_MS) {
    lastDht = now;
    readDhtSensor();
  }

  evaluateAlarms();
  applyAlarmOutputs();

  if (now - lastLcd >= LCD_MS) {
    lastLcd = now;
    lcdPage ^= 1;
    updateLcd();
  }

  if (now - lastLog >= LOG_MS) {
    lastLog = now;
    printCsvLine();
  }
}

void readAnalogSensors() {
  int rawLm35 = analogRead(PIN_LM35);
  samples.lm35C = (rawLm35 * 5.0 / 1023.0) * 100.0;
  samples.ldr = analogRead(PIN_LDR);
  samples.water = analogRead(PIN_WATER);
}

void readDhtSensor() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    samples.dhtOk = false;
    return;
  }
  samples.hum = h;
  samples.dhtC = t;
  samples.dhtOk = true;
}

void evaluateAlarms() {
  uint8_t bits = 0;

  float tempC = samples.lm35C;
  if (samples.dhtOk) {
    tempC = max(samples.lm35C, samples.dhtC);
  }

  if (tempC >= TEMP_HI_C) {
    bits |= ALARM_TEMP_HI;
  }
  if (tempC <= TEMP_LO_C) {
    bits |= ALARM_TEMP_LO;
  }
  if (samples.dhtOk && samples.hum >= HUM_HI_PCT) {
    bits |= ALARM_HUM_HI;
  }
  if (samples.water >= WATER_HI) {
    bits |= ALARM_WATER_HI;
  }

  alarmBits = bits;
}

void applyAlarmOutputs() {
  bool on = (alarmBits != 0);
  digitalWrite(PIN_ALARM_LED, on ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
  digitalWrite(PIN_RELAY, on ? HIGH : LOW);
}

void updateLcd() {
  lcd.clear();

  if (lcdPage == 0) {
    // T:23.4C N:%48  (dtostrf: Uno'da snprintf %f yok)
    char tbuf[8];
    dtostrf(samples.lm35C, 4, 1, tbuf);

    lcd.setCursor(0, 0);
    lcd.print(F("T:"));
    lcd.print(tbuf);
    lcd.print(F("C N:"));
    if (samples.dhtOk) {
      lcd.print('%');
      lcd.print((int)(samples.hum + 0.5f));
    } else {
      lcd.print(F("--"));
    }

    lcd.setCursor(0, 1);
    lcd.print(F("Su:"));
    lcd.print(samples.water);
    lcd.print(F(" L:"));
    lcd.print(samples.ldr);
  } else {
    DateTime now = rtc.now();
    char line0[17];
    snprintf(line0, sizeof(line0), "%02u.%02u %02u:%02u:%02u",
             now.day(), now.month(), now.hour(), now.minute(), now.second());
    lcd.setCursor(0, 0);
    lcd.print(line0);
    lcd.setCursor(0, 1);
    if (alarmBits == 0) {
      lcd.print(F("ALARM:YOK"));
    } else {
      lcd.print(F("ALARM:VAR "));
      lcd.print(alarmBits);
    }
  }
}

void printCsvLine() {
  DateTime now = rtc.now();

  // ts
  char ts[20];
  snprintf(ts, sizeof(ts), "%04u-%02u-%02uT%02u:%02u:%02u",
           now.year(), now.month(), now.day(),
           now.hour(), now.minute(), now.second());
  Serial.print(ts);
  Serial.print(',');

  // temp_lm35_c
  Serial.print(samples.lm35C, 2);
  Serial.print(',');

  // temp_dht_c, hum_pct — DHT başarısızsa boş alan
  if (samples.dhtOk) {
    Serial.print(samples.dhtC, 2);
    Serial.print(',');
    Serial.print(samples.hum, 2);
  } else {
    Serial.print(',');
  }
  Serial.print(',');

  Serial.print(samples.ldr);
  Serial.print(',');
  Serial.print(samples.water);
  Serial.print(',');
  Serial.println(alarmBits);
}
