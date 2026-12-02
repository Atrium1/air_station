# air_station

Arduino Uno starter kit ile oda-içi ortam / hava istasyonu MVP’si.

Sensörlerden ısı, nem, ışık ve su seviyesi okunur; RTC ile zaman damgalı **CSV** satırları USB Serial’e yazılır. 16×2 I2C LCD canlı değerleri gösterir; eşik aşımında LED, aktif buzzer ve röle alarm verir. Kayıt için tercih edilen yol: **Android telefon + OTG + USB serial uygulaması**.

Dış ortam geçişi: [docs/dis_ortam_yol_haritasi.md](docs/dis_ortam_yol_haritasi.md)

## Malzemeler (MVP)

| Parça | Görev |
|--------|--------|
| Arduino Uno R3 + USB kablo | Kontrol + Serial log + güç |
| Breadboard + jumper’lar | Bağlantı |
| DHT (ısı-nem) | Nem + sıcaklık (seyrek) |
| LM35 | Sıcaklık (sık) |
| LDR + 10K direnç | Işık |
| Su seviye sensörü | Nemlilik / sızıntı (analog) |
| RTC (CR2032) | Zaman damgası |
| 16×2 I2C LCD | Canlı gösterim |
| LED + 220Ω | Alarm göstergesi |
| Aktif buzzer | Alarm sesi |
| 5V röle modülü | Alarm çıkışı (harici yük anahtarı) |

**Güç:** USB / 5V duvar adaptörü. 9V pil ile 7/24 kullanım önerilmez.

## Varsayımlar

Kod ve bu README şu varsayımlarla yazıldı (kitinize göre değiştirin):

| Öğe | Varsayılan | Nerede değişir |
|------|------------|----------------|
| DHT tipi | DHT11 | `DHTTYPE` |
| RTC | DS1307 | `RTC_DS1307` → gerekirse `RTC_DS3231` |
| LCD I2C adresi | `0x27` | `LCD_ADDR` (`0x3F` de yaygındır) |
| Buzzer | Aktif (HIGH/LOW) | — |
| LDR düzeni | 5V — LDR — A1 — 10K — GND | Daha parlak → genelde **daha yüksek** ADC |

## Bağlantı özeti

| İşlev | Pin | Not |
|--------|-----|-----|
| I2C SDA | A4 | LCD + RTC ortak hat |
| I2C SCL | A5 | |
| LM35 Vout | A0 | VCC→5V, GND→GND |
| LDR orta nokta | A1 | 10K gerilim bölücü (yukarı) |
| Su seviye analog | A2 | Modül ipek yazısına göre VCC/GND |
| DHT data | D2 | Modülde yoksa data↔5V arası 10K pull-up |
| Alarm LED | D3 | 220Ω seri, sonra GND |
| Aktif buzzer sinyal | D4 | Modül VCC/GND/SIG |
| Röle IN | D5 | Röle 5V + **ortak GND**; yükü kontaklardan geçirin |
| USB Serial | USB | Log + besleme |

LCD adresi `0x27`, DS1307 adresi `0x68` — çakışma beklenmez.

### LDR

```
5V ---- LDR ----+---- A1
                |
               10K
                |
               GND
```

### LED

```
D3 ---- 220Ω ---- LED(+) ---- LED(−) ---- GND
```

### Güç uyarısı

- Breadboard güç modülü ile USB’yi aynı 5V hattına **eşzamanlı** bağlamayın (geri besleme riski).
- Ortak toprak (GND) tüm modüllerde bağlı olsun.
- Röle bobini / yük akımı USB 500 mA bütçesini zorlamasın; mümkünse röle modüllü (transistor’lü) kart kullanın.

## Kütüphaneler

Arduino IDE → **Sketch → Include Library → Manage Libraries**:

1. **DHT sensor library** (Adafruit) — bağımlılık: **Adafruit Unified Sensor**
2. **RTClib** (Adafruit)
3. **LiquidCrystal I2C** (Frank de Brabander)

Kart: **Arduino Uno**. Sketch: [`firmware/air_station/air_station.ino`](firmware/air_station/air_station.ino)

## Eşikler

Dosyanın üstündeki sabitler:

| Sabit | Anlam | Varsayılan |
|--------|--------|------------|
| `TEMP_HI_C` | Yüksek sıcaklık | 30.0 °C |
| `TEMP_LO_C` | Düşük sıcaklık | 10.0 °C |
| `HUM_HI_PCT` | Yüksek nem | 70 % |
| `WATER_HI` | Su ADC eşiği | 400 |

Sıcaklık alarmında DHT OK ise `max(LM35, DHT)`, değilse yalnız LM35 kullanılır.

Alarm bitmask (CSV `alarm` sütunu):

| Bit | Anlam |
|-----|--------|
| 0 | Sıcaklık yüksek |
| 1 | Sıcaklık düşük |
| 2 | Nem yüksek |
| 3 | Su yüksek |

Örnek: `5` = bit0+bit2 → sıcaklık yüksek + nem yüksek.

## Çalıştırma

1. Bağlantıları yapın; Uno’yu USB ile bilgisayara bağlayın.
2. Gerekli kütüphaneleri kurun.
3. Sketch’i Uno’ya yükleyin.
4. **Serial Monitor** açın: 9600 baud. İlk satır CSV başlığı olmalı:

```text
ts,temp_lm35_c,temp_dht_c,hum_pct,ldr,water,alarm
```

5. LCD sayfa 0: sıcaklık / nem / su / LDR; sayfa 1: tarih-saat / alarm.

### RTC saatini ayarlama

1. `SET_RTC_ON_FLASH` değerini `1` yapın, yükleyin (derleme tarihi/saati yazılır).
2. Tekrar `0` yapıp yükleyin — her açılışta saati sıfırlamaz.

## Android OTG ile CSV kayıt

iPhone varsayılmaz; **Android + OTG** yolu:

1. Telefonun USB host (OTG) desteklediğinden emin olun; OTG adaptör kullanın.
2. Play Store’dan bir **USB Serial / UART** uygulaması kurun (ör. “Serial USB Terminal”).
3. Uno’yu bağlayın; cihazı seçin: **9600 baud, 8N1**.
4. Uygulamada **log to file / kaydet** açın; gerekirse ekran uykusunu kapatın.
5. Dosyayı telefona kaydedip Sheets/Excel ile açın.

### Güç + telefon

| Düzen | Not |
|--------|-----|
| Tek OTG kablo (telefon Uno’yu besler) | Kolay; telefon pili erir, uzun 7/24 için zayıf |
| Duvar USB ile Uno + OTG hub / Y-kablo ile telefon log | Tercih edilen uzun oturum |

## CSV formatı

```text
ts,temp_lm35_c,temp_dht_c,hum_pct,ldr,water,alarm
2026-11-26T20:15:03,23.40,23.10,48.00,612,120,0
```

- `ts`: RTC’den `YYYY-MM-DDTHH:MM:SS`
- DHT okunamazsa `temp_dht_c` ve `hum_pct` **boş** bırakılır (`,,`)
- `ldr` / `water`: 0–1023 ham ADC
- `alarm`: bitmask (0 = alarm yok)
- Satır aralığı: ~2 s (`LOG_MS`)

## Sorun giderme

| Belirti | Ne denemeli |
|---------|-------------|
| LCD boş | I2C kablo SDA/SCL; `LCD_ADDR` → `0x3F`; I2C scanner sketch |
| “RTC yok” / saat yanlış | DS1307 mi DS3231 mi; pil; `SET_RTC_ON_FLASH` |
| Nem/DHT boş CSV | Kablo, pull-up, `DHTTYPE` (DHT11/DHT22), 3 sn bekleyin |
| Su hep 0 veya hep yüksek | Kuru/ıslak ADC okuyup `WATER_HI` kalibre edin |
| Alarm sürekli | Eşikleri oda koşullarına göre yükseltin/düşürün |
| Derleme hatası kütüphane | Adafruit Unified Sensor + DHT + RTClib + LiquidCrystal I2C |

## Zamanlama (firmware)

| Görev | Aralık |
|--------|--------|
| LM35, LDR, su | 500 ms |
| DHT | 3000 ms |
| LCD sayfa değişimi | 1500 ms |
| CSV log | 2000 ms |
| Alarm | her `loop()` |

`loop()` içinde `delay()` yok (`millis()` tabanlı).

## Repo yapısı

```text
air_station/
├── README.md
├── docs/
│   └── dis_ortam_yol_haritasi.md
└── firmware/
    └── air_station/
        └── air_station.ino
```

## Lisans / kapsam

MVP yalnızca listedeki kit parçalarını kullanır; Wi‑Fi / SD / Ethernet varsayılmaz. ESP8266/ESP32 kablosuz log opsiyonel sonraki adımdır — ayrıntılar dış ortam yol haritasında.
