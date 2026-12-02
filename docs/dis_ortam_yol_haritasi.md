# Dış ortam yol haritası

Bu belge, oda-içi MVP’yi dışarı taşıırken dikkat edilecek noktaları özetler. ESP veya ek kablosuz donanım **zorunlu değildir**; ayrı bir sonraki adımdır.

## 1. Kutu, havalandırma, damlama

- Plastik kutuyu kullanın; elektronik (Uno, breadboard, röle) kutunun kuru tarafında kalsın.
- DHT / LM35 için küçük havalandırma delikleri açın; yağmurun doğrudan içeri girmemesi için delikleri alta veya yana, damlama kenarı ile koruyun.
- Su seviye sensörünü yalnızca ölçülecek noktaya (oluk, saksı tabağı vb.) uzatın; anakartı ıslatmayın.

## 2. Güç

- **9V pil ile 7/24 çalıştırmayın** — çabuk biter, gerilim düşer, ölçüm bozulur.
- Duvar USB adaptörü (5V) veya kaliteli powerbank tercih edin.
- Dışarıda priz yoksa powerbank + kısa USB kablo; soğukta kapasite düşer, yedek planlayın.
- Breadboard güç modülünü kullanıyorsanız USB ile aynı 5V hattını **aynı anda beslemeyin** (geri besleme riski). Ortak GND şart.

## 3. Su, korozyon, breadboard

- Breadboard dış ortamda gevşer ve oksitlenir. MVP doğrulandıktan sonra jumper’ları lehimli kablo / tipik “sensor → terminal” düzenine geçirin.
- Su seviye ve nemli hava kontakları korozyona açıktır; konnektörleri koruyun, gerekirse periyodik temizleyin.
- Röle ile anahtarlanan yük (fan, lamba) için mutlaka röle kontaklarını kullanın; Uno pininden yük çekmeyin.

## 4. LDR ve güneş

- Doğrudan güneş LDR’yi doyurur (ADC tavan / anlamsız değer). Sensörü gölgeli veya dağınık ışık alan tarafa koyun.
- Dışarıda “gündüz/gece” eşiğini yeniden kalibre edin; oda değerleri geçerli olmayabilir.
- İleride alarm’a ışık eşiği eklenecekse ham LDR aralığını birkaç gün loglayıp karar verin.

## 5. DHT / LM35 dış ortam limitleri

- DHT11 tipik olarak dar bir sıcaklık/nem aralığında güvenilirdir; yoğuşma ve aşırı nem okumayı bozar.
- LM35 analogdur; uzun kablo gürültü ekler — kısa tutun veya ekranlı/gürültü azaltma düşünün.
- Yoğuşma riskinde elektronik tarafı silika jel / sızdırmaz bölme ile ayırın.

## 6. Sonraki adım (opsiyonel): ESP + telefon hotspot

Kitte Wi‑Fi yok. Kablosuz log isterseniz **ayrıca** ESP8266 veya ESP32 alın:

1. Sensörleri ESP’ye taşıyın veya Uno’dan Serial ile ESP’ye aktarın (ayrı firmware).
2. Telefon hotspot’una bağlanıp HTTP/MQTT veya basit TCP ile CSV benzeri satır gönderin.
3. Bu repo MVP’si USB Serial + Android OTG yolunu korur; ESP kodu ayrı sketch/dal olmalıdır.

## İleride eklenebilecek kit parçaları (zorunlu değil)

HC-SR04, alev, mikrofon, SW-520, NFC, keypad, 8×8 matrix, step motor vb. bu yol haritasının parçası değildir; ihtiyaç olursa ayrı özellik olarak tasarlanmalıdır.
