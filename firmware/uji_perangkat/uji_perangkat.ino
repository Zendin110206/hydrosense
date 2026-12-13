/*
 * uji_perangkat
 * Sketch untuk mengecek PCB HydroSense bagian demi bagian sebelum firmware utama dipakai.
 *
 * Cara pakai:
 *   1. Upload sketch ini, buka Serial Monitor 115200, pilih "Newline" di kanan bawah.
 *   2. Ketik angka menu lalu Enter.
 *   3. Uji relay TANPA pompa terlebih dahulu.
 *
 * Pin di bawah harus sama dengan firmware/HydroSense/konfigurasi.h.
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

const int PIN_DHT22 = 4;
const int PIN_DS18B20 = 13;
const int PIN_TDS = 34;
const int PIN_TRIG = 26;
const int PIN_ECHO = 27;
const int PIN_LED_HIJAU = 16;
const int PIN_LED_KUNING = 17;
const int PIN_LED_MERAH = 32;
const int PIN_BUZZER = 33;
const int PIN_RELAY_SIRKULASI = 23;
const int PIN_RELAY_ISI_ULANG = 25;

const bool RELAY_AKTIF_LOW = true;   // samakan dengan konfigurasi.h
uint8_t alamatLcd = 0x27;            // diperbarui otomatis oleh menu 1

DHT dht(PIN_DHT22, DHT22);
OneWire jalurOneWire(PIN_DS18B20);
DallasTemperature ds18b20(&jalurOneWire);

void tulisRelay(int pin, bool nyala) {
  bool levelPin = RELAY_AKTIF_LOW ? !nyala : nyala;
  digitalWrite(pin, levelPin ? HIGH : LOW);
}

void siapkanSatuRelay(int pin) {
  gpio_set_level((gpio_num_t)pin, RELAY_AKTIF_LOW ? HIGH : LOW);   // MATI sebelum jadi output
  pinMode(pin, OUTPUT);
  tulisRelay(pin, false);
}

void tampilkanMenu() {
  Serial.println();
  Serial.println("========= HydroSense: uji perangkat =========");
  Serial.println("1  Cari alamat LCD (I2C scanner)");
  Serial.println("2  Uji LCD (tulis teks)");
  Serial.println("3  Uji LED hijau, kuning, merah");
  Serial.println("4  Uji buzzer (1 detik)");
  Serial.println("5  Uji relay 1 sirkulasi  (ON 3 detik, lalu OFF)");
  Serial.println("6  Uji relay 2 isi ulang  (ON 3 detik, lalu OFF)");
  Serial.println("7  Baca semua sensor 10 kali (untuk kalibrasi)");
  Serial.println("Ketik angka lalu Enter.");
}

void setup() {
  siapkanSatuRelay(PIN_RELAY_SIRKULASI);
  siapkanSatuRelay(PIN_RELAY_ISI_ULANG);

  Serial.begin(115200);
  delay(300);

  pinMode(PIN_LED_HIJAU, OUTPUT);
  pinMode(PIN_LED_KUNING, OUTPUT);
  pinMode(PIN_LED_MERAH, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_TDS, ADC_11db);

  Wire.begin();   // SDA 21, SCL 22
  dht.begin();
  ds18b20.begin();

  tampilkanMenu();
}

void loop() {
  if (!Serial.available()) return;
  String pilihan = Serial.readStringUntil('\n');
  pilihan.trim();
  if (pilihan == "") return;

  if (pilihan == "1") cariAlamatLcd();
  else if (pilihan == "2") ujiLcd();
  else if (pilihan == "3") ujiLed();
  else if (pilihan == "4") ujiBuzzer();
  else if (pilihan == "5") ujiRelay(PIN_RELAY_SIRKULASI, "relay 1 (sirkulasi, H4)");
  else if (pilihan == "6") ujiRelay(PIN_RELAY_ISI_ULANG, "relay 2 (isi ulang, H7)");
  else if (pilihan == "7") bacaSensor();
  else Serial.println("Pilihan tidak dikenal.");

  tampilkanMenu();
}

void cariAlamatLcd() {
  Serial.println("Mencari perangkat I2C...");
  int jumlah = 0;
  for (uint8_t alamat = 1; alamat < 127; alamat++) {
    Wire.beginTransmission(alamat);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Ditemukan di alamat 0x%02X\n", alamat);
      alamatLcd = alamat;
      jumlah++;
    }
  }
  if (jumlah == 0) {
    Serial.println("  Tidak ada. Cek kabel SDA (GPIO21), SCL (GPIO22), 5V, dan GND di H3.");
  } else {
    Serial.printf("  Tulis alamat 0x%02X ke ALAMAT_LCD di konfigurasi.h\n", alamatLcd);
  }
}

void ujiLcd() {
  LiquidCrystal_I2C lcd(alamatLcd, 16, 2);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("HydroSense uji");
  lcd.setCursor(0, 1);
  lcd.print("LCD OK 0x");
  lcd.print(alamatLcd, HEX);
  Serial.printf("Teks dikirim ke LCD 0x%02X. Tidak terlihat? Putar potensiometer\n", alamatLcd);
  Serial.println("biru di belakang LCD (kontras) pelan-pelan.");
}

void ujiLed() {
  int pin[3] = { PIN_LED_HIJAU, PIN_LED_KUNING, PIN_LED_MERAH };
  const char *nama[3] = { "hijau", "kuning", "merah" };
  for (int i = 0; i < 3; i++) {
    Serial.printf("LED %s menyala 1 detik\n", nama[i]);
    digitalWrite(pin[i], HIGH);
    delay(1000);
    digitalWrite(pin[i], LOW);
  }
}

void ujiBuzzer() {
  Serial.println("Buzzer berbunyi 1 detik");
  digitalWrite(PIN_BUZZER, HIGH);
  delay(1000);
  digitalWrite(PIN_BUZZER, LOW);
}

void ujiRelay(int pin, const char *nama) {
  Serial.printf("%s: ON. Harus terdengar klik dan lampu relay menyala.\n", nama);
  tulisRelay(pin, true);
  delay(3000);
  tulisRelay(pin, false);
  Serial.printf("%s: OFF. Harus klik lagi dan lampu relay padam.\n", nama);
  Serial.println("Jika terbalik (menyala saat OFF), ubah RELAY_AKTIF_LOW menjadi false.");
}

float ukurJarakCm() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(20);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long durasi = pulseIn(PIN_ECHO, HIGH, 30000);
  return durasi == 0 ? -1 : durasi / 58.0;
}

void bacaSensor() {
  Serial.println("Jarak(cm) | Suhu air(C) | TDS(mV) | Udara(C) | RH(%)");
  for (int i = 0; i < 10; i++) {
    ds18b20.requestTemperatures();   // menunggu sekitar 750 ms
    float suhuAir = ds18b20.getTempCByIndex(0);
    long total = 0;
    for (int s = 0; s < 20; s++) {
      total += analogReadMilliVolts(PIN_TDS);
      delay(2);
    }
    Serial.printf("%8.1f | %11.2f | %7ld | %8.1f | %5.0f\n",
                  ukurJarakCm(), suhuAir, total / 20,
                  dht.readTemperature(), dht.readHumidity());
    delay(1200);
  }
  Serial.println("Jarak -1 = tidak ada pantulan. Suhu air -127 = DS18B20 tidak terbaca.");
  Serial.println("Udara nan = DHT22 tidak terbaca.");
}
