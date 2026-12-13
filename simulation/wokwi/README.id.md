[English](README.md) | **Bahasa Indonesia**

# Simulasi Wokwi

[Wokwi](https://wokwi.com) adalah simulator elektronika yang berjalan di browser. Di sini Wokwi menjalankan firmware HydroSense pada ESP32 virtual, sehingga tim bisa menguji logika (aturan status, pengaman pompa, perintah MQTT) tanpa papan asli.

**Yang dibuktikan:** logika program saja. Simulasi tidak membuktikan ketelitian sensor, sambungan kabel, tegangan, polaritas relay, atau zona buta JSN-SR04T. Hasil simulasi ada di [docs/testing.id.md](../../docs/testing.id.md).

## Isi folder

| File | Isi |
|---|---|
| [`sketch/sketch.ino`](sketch/sketch.ino) | Firmware yang digabung menjadi satu file. Dibuat oleh [`tools/buat_sketch_wokwi.py`](../../tools/buat_sketch_wokwi.py); jangan diedit langsung. |
| [`diagram.json`](diagram.json) | Rangkaian virtual: komponen dan kabelnya |
| [`libraries.txt`](libraries.txt) | Library yang dipasang Wokwi sebelum compile |

## Bedanya dengan alat asli

| | Alat asli | Wokwi |
|---|---|---|
| ID alat di topik MQTT | `hydrosense-tt48-kel9` | `hydrosense-tt48-kel9-wokwi` |
| Modul relay | aktif LOW | aktif HIGH |
| Jarak penuh / kosong | 25 / 55 cm (diukur di lokasi) | 5 / 30 cm |
| Toleransi jarak | 3 cm | 1 cm |
| Sensor level | JSN-SR04T | HC-SR04 (pulsa TRIG/ECHO sama) |
| Sensor TDS | DFRobot SEN0244 | potensiometer di GPIO 34 |
| Pompa | dua pompa 12 V | dua LED biru yang dinyalakan relay |
| Papan ESP32 | DevKit V1 di PCB tim | komponen ESP32 DevKitC V4 |
| Pembagi tegangan ECHO | 1 kΩ / 1,8 kΩ di PCB | tidak digambar (tidak diperlukan di simulator) |
| WiFi | dari `rahasia.h` | `Wokwi-GUEST` |
| Telegram, Google Sheets | aktif jika diisi | kosong, jadi tidak aktif |

Pin yang dipakai sama dengan alat asli.

## Cara menjalankan

1. Buka https://wokwi.com/projects/new/esp32. Untuk mencoba tidak perlu akun; masuk (sign in) jika ingin menyimpan proyek.
2. Di tab `sketch.ino`, ganti seluruh isinya dengan isi [`sketch/sketch.ino`](sketch/sketch.ino).
3. Di tab `diagram.json`, ganti seluruh isinya dengan isi [`diagram.json`](diagram.json).
4. Buka tab **Library Manager**, klik **+** dan tambahkan library apa saja, supaya Wokwi membuat tab `libraries.txt`. Ganti isinya dengan [`libraries.txt`](libraries.txt).
5. Tekan tombol hijau **Start**. Compile pertama butuh beberapa menit. Setelah itu Serial Monitor menampilkan baris `[DATA]` setiap 2 detik.

Selama simulasi berjalan, klik komponen untuk mengubah nilainya: HC-SR04 untuk jarak ke air, DS18B20 untuk suhu air, DHT22 untuk suhu dan kelembapan udara, dan potensiometer untuk tegangan TDS.

Dengan jarak simulasi, level % = (30 − jarak dalam cm) ÷ 25 × 100. Contohnya, jarak 12 cm menghasilkan sekitar 72 % dan 25 cm menghasilkan 20 %.

## Mengirim perintah

1. Buka aplikasi MQTT, misalnya HiveMQ WebSocket client di https://www.hivemq.com/demos/websocket-client/, lalu sambungkan ke `broker.hivemq.com`.
2. Subscribe ke `hydrosense/hydrosense-tt48-kel9-wokwi/#` untuk melihat pesan `data`, `status`, dan `ack`.
3. Publish perintah, misalnya `sir:off#1`, ke `hydrosense/hydrosense-tt48-kel9-wokwi/cmd`. Balasannya muncul di `.../ack`, dan Serial Monitor menulis `[PERINTAH] sir:off -> diterima`.

Daftar perintah dan format pesan: [docs/mqtt-contract.id.md](../../docs/mqtt-contract.id.md).

Jalankan satu simulasi saja dalam satu waktu. Semua simulasi Wokwi memakai ID klien MQTT yang sama, sehingga dua simulasi akan saling memutus dari broker.

## Mensimulasikan sensor rusak

Hentikan simulasi, hapus satu sambungan di `diagram.json`, lalu jalankan lagi:

- sambungan antara `temp1:DQ` dan `esp:13` → DS18B20 rusak: SENSOR ERROR, TDS ditandai estimasi, pompa tetap diatur oleh level;
- sambungan antara `sonar:ECHO` dan `esp:27` → sensor level rusak: SENSOR ERROR dan kedua pompa mati.

## Memperbarui sketch

Setiap kali ada perubahan di `firmware/HydroSense/`, jalankan perintah ini dari folder utama repositori, lalu commit `sketch/sketch.ino` yang baru:

```sh
python tools/buat_sketch_wokwi.py
```

CI menjalankan skrip yang sama dengan `--check` dan gagal jika sketch tidak lagi sama dengan firmware.
