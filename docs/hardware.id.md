[English](hardware.md) | **Bahasa Indonesia**

# Perangkat keras

Komponen, susunan pin ESP32, jalur daya, dan header pada papan yang sudah disolder. Halaman ini disusun dari proposal proyek dan panduan perakitan papan yang ditulis oleh Richo Alifian Nokie.

**Status (13 Desember 2026):** papan sudah disolder. Firmware belum pernah dijalankan di papan ini, jadi isi halaman ini belum dibuktikan dengan uji perangkat keras.

## Rak

![Desain 3D rak NFT dua tingkat dengan tandon, sensor, dan panel elektronik](images/rack.id.webp)

![Tampak depan, samping, atas, dan isometrik desain 3D](images/views.id.webp)

Gambar di atas adalah render desain, bukan foto.

- Rak besi hollow dua tingkat, kira-kira 1,3 × 0,65 × 1,1 m, dengan empat pipa PVC 3 inci dan 32 lubang tanam. Pipa dibuat miring sekitar 1,5° supaya larutan nutrisi mengalir kembali ke tandon.
- Tandon utama 40 L berada di bawah rak, dengan pompa sirkulasi di dalamnya. Probe TDS dan DS18B20 tercelup di larutan, sedangkan JSN-SR04T dipasang di tutup tandon dan menghadap ke permukaan air.
- Tandon cadangan berada di samping rak bersama pompa isi ulang. Tandon ini tidak punya sensor sendiri.
- Panel elektronik dipasang di tiang rak; LCD dan tiga LED ada di tutup depannya. DHT22 dipasang di luar box, dekat tanaman.

## Komponen

| # | Komponen | Jml | Keterangan |
|---|---|---|---|
| 1 | ESP32 DevKit V1 | 1 | WiFi 2,4 GHz, ADC 12-bit |
| 2 | DHT22 | 1 | Suhu dan kelembapan udara |
| 3 | Probe DS18B20 tahan air + resistor 4,7 kΩ | 1 | Suhu air, jalur 1-Wire |
| 4 | Sensor TDS DFRobot Gravity Analog (SEN0244) | 1 | 0–1000 ppm, ±10 % skala penuh, keluaran 0–2,3 V |
| 5 | Sensor ultrasonik tahan air JSN-SR04T + resistor 1 kΩ dan 1,8 kΩ | 1 | Level tandon; resistor menurunkan pulsa ECHO 5 V |
| 6 | LCD 16 × 2 dengan modul I2C | 1 | Alamat 0x27 (kadang 0x3F) |
| 7 | LED hijau, kuning, merah + resistor 220 Ω | 3 | Lampu status |
| 8 | Buzzer aktif 5 V + transistor NPN 2N2222 + resistor 1 kΩ | 1 set | Alarm BAHAYA |
| 9 | Modul relay 1-channel 5 V | 2 | Aktif LOW, kontak 10 A |
| 10 | Pompa DC 12 V | 2 | Sirkulasi dan isi ulang |
| 11 | Dioda 1N4007 | 2 | Pelindung flyback, satu di tiap pompa |
| 12 | Power supply 12 V 5 A | 1 | Daya untuk pompa dan papan |
| 13 | Modul step-down LM2596 | 1 | 12 V → 5 V |
| 14 | Kapasitor elektrolit 100 µF (C1) | 1 | Menjaga jalur 5 V tetap stabil |
| 15 | Box panel, PCB lubang, terminal, kabel, sekring 5 A | 1 set | Panel elektronik |
| 16 | Pipa PVC 3 inci, rangka besi hollow, tandon utama 40 L, tandon cadangan | 1 set | Rak NFT |

Setiap pompa butuh kanal relay sendiri, jadi rancangan memakai dua modul 1-channel. Pastikan kedua modul tersedia dan uji keduanya sebelum pompa dipasang ([Sebelum memasang pompa](#sebelum-memasang-pompa)).

## Susunan pin

Pin diambil dari `firmware/HydroSense/konfigurasi.h`, sama dengan Gambar 5.2 proposal dan papan yang sudah disolder.

![Susunan pin ESP32](images/pins.id.webp)

| Komponen | Sinyal | GPIO ESP32 | Header papan |
|---|---|---|---|
| DHT22 | DATA | 4 | H1 |
| DS18B20 | DQ, dengan pull-up R3 4,7 kΩ ke 3,3 V | 13 | H5 |
| Sensor TDS | keluaran analog (A) | 34 | H10 |
| JSN-SR04T | TRIG | 26 | H6 |
| JSN-SR04T | ECHO, lewat pembagi tegangan R4 1 kΩ / R5 1,8 kΩ | 27 | H6 |
| LCD | SDA / SCL | 21 / 22 | H3 |
| LED hijau | lewat R1 220 Ω | 16 | H2 (G) |
| LED kuning | lewat R2 220 Ω | 17 | H2 (Y) |
| LED merah | lewat R6 220 Ω | 32 | H9 (R) |
| Buzzer | basis Q1 lewat R7 1 kΩ | 33 | di papan |
| Relay 1, pompa sirkulasi | IN | 23 | H4 |
| Relay 2, pompa isi ulang | IN | 25 | H7 |

GPIO 34 termasuk ADC1. ESP32 tidak bisa membaca pin ADC2 saat WiFi menyala, jadi sinyal analog TDS harus tetap di pin ADC1.

## Daya

```text
Adaptor 12 V 5 A ── sekring 5 A ──┬── kontak relay ── pompa (12 V)
                                  └── J1 ── LM2596, diatur 5,0 V ── jalur 5 V

Jalur 5 V   → VIN ESP32, C1, relay (H4, H7), LCD (H3), sensor ultrasonik (H6), buzzer
Pin 3V3 ESP32 → DHT22 (H1), DS18B20 (H5), sensor TDS (H10)
Semua titik GND disatukan.
```

- Atur keluaran LM2596 ke 5,0 V (4,9–5,1 V masih aman) **sebelum** disambungkan ke papan.
- ESP32 membuat 3,3 V sendiri dari VIN. Saat ESP32 dilepas dari soketnya, pin 3,3 V terbaca 0 V; itu normal.
- Tegangan 12 V pompa tidak pernah lewat papan. Papan hanya memberi sinyal ke input relay. Setiap relay menyambung kabel + pompanya: COM ke +12 V yang sudah lewat sekring, NO ke + pompa, dan − pompa kembali ke GND. Dioda 1N4007 dipasang di kedua kaki pompa dengan sisi bergaris (katoda) di sisi +.
- Jangan pernah menyambungkan 5 V ke GND, ke jalur 3,3 V, atau ke pin sensor dan GPIO. Pin ESP32 hanya tahan 3,3 V.
- Banyak papan ESP32 tidak boleh mendapat daya dari USB dan VIN bersamaan. Jika belum yakin papanmu aman untuk itu, cabut adaptor 12 V selama kabel USB tersambung.

## Header papan

Papan berupa PCB lubang berukuran 52 × 32 lubang. Komponen dicolokkan ke header dengan kabel jumper. Urutan pin di bawah mengikuti tulisan pada gambar papan, dari atas ke bawah.

![Tata letak papan dengan header H1–H10 dan J1](images/pcb.id.webp)

*C1 adalah kapasitor elektrolit 100 µF. Kaki + ke 5 V dan kaki − (sisi bergaris) ke GND; jika terbalik, kapasitor bisa rusak.*

| Header | Komponen | Pin (atas ke bawah) | Daya |
|---|---|---|---|
| H1 | DHT22 | GND, 3V3, DATA | 3,3 V |
| H2 | LED hijau dan kuning | G, Y, GND | GPIO 16 / 17 lewat R1 / R2 |
| H3 | LCD (I2C) | GND, 5V, SDA, SCL | 5 V |
| H4 | Relay 1 (sirkulasi) | GND, IN, VCC | 5 V |
| H5 | DS18B20 | GND, DQ, 3V3 | 3,3 V |
| H6 | JSN-SR04T | GND, ECHO, TRIG, 5V | 5 V |
| H7 | Relay 2 (isi ulang) | GND, IN, VCC | 5 V |
| H9 | LED merah | R, GND | GPIO 32 lewat R6 |
| H10 | Sensor TDS | A, 3V3, GND | 3,3 V |
| J1 | Masukan 12 V (terminal sekrup) | − (GND), + (12 V) | 12 V khusus untuk LM2596 |

Label header melompat dari H7 ke H9; di antaranya ada Q1, transistor buzzer. Buzzer, Q1, LM2596, dan C1 disolder langsung di papan. Untuk LED, kaki panjang (+) ke G, Y, atau R dan kaki pendek (−) ke GND.

## Komponen pelindung

| Komponen | Letak | Alasan |
|---|---|---|
| R4 1 kΩ dan R5 1,8 kΩ | ECHO → GPIO 27 | JSN-SR04T mengirim pulsa 5 V. Pembagi tegangan menurunkannya menjadi 5 × 1,8 ÷ 2,8 ≈ 3,2 V, aman untuk ESP32. |
| R3 4,7 kΩ | jalur data DS18B20 ke 3,3 V | Pull-up untuk jalur 1-Wire. Tanpa resistor ini jalur "melayang" dan pembacaan gagal (−127 °C). |
| R1, R2, R6 220 Ω | LED | Membatasi arus: (3,3 V − sekitar 2 V) ÷ 220 Ω ≈ 6 mA. |
| Q1 2N2222 dan R7 1 kΩ | Buzzer | Pin GPIO tidak kuat menyalakan buzzer 5 V secara langsung. Q1 menyambung kaki − buzzer ke GND; R7 membatasi arus basis sekitar 2,6 mA. |
| C1 100 µF | Jalur 5 V | Menahan tegangan supaya tetap stabil saat relay atau buzzer menyala. |
| 1N4007 di tiap pompa | Di kedua kaki pompa | Meredam lonjakan tegangan saat motor pompa dimatikan. |
| Sekring 5 A | Catu 12 V | Membatasi kerusakan jika terjadi korsleting. |
| Relay OFF saat menyala | H4, H7 | Firmware menulis OFF ke kedua pin relay sebelum pin dijadikan output. |

Empat hal lain yang perlu diperhatikan:

- **Jalur LCD.** Modul LCD bekerja dengan 5 V dan bisa menarik SDA dan SCL ke 5 V. Ukur SDA ke GND saat LCD diam. Jika terbaca sekitar 5 V, lepas resistor pull-up pada modul LCD (atau pakai level shifter I2C) sebelum dipakai lama. Papan kami memakai level converter 4 kanal: HV di sisi 5 V bersama LCD, LV di sisi 3,3 V bersama ESP32.
- **Sensor ultrasonik di papan kami.** Papan yang dibuat Desember 2026 memakai HC-SR04. Pin dan kodenya sama, tetapi tidak tahan air, jadi jauhkan dari percikan.
- **Zona buta JSN-SR04T.** Sensor tidak bisa mengukur jarak yang lebih dekat dari sekitar 20–25 cm. Pasang sensor sehingga permukaan air tertinggi masih sekitar 25 cm di bawahnya; pakai braket jika tandonnya pendek.
- **Kabel TDS.** Jauhkan kabel probe TDS dari kabel pompa supaya pembacaan tidak terganggu.

## Sebelum memasang pompa

Pemeriksaan ini mengikuti checklist di panduan perakitan papan karya Richo Alifian Nokie. Jika ada hasil yang tidak sesuai, matikan daya dan cari penyebabnya sebelum lanjut.

**A. Daya mati, ESP32 dilepas dari soket, multimeter mode tes sambung (bip)**

- Tidak bip antara 5 V dan GND (VIN dan GND di soket), 3,3 V dan GND, 12 V dan GND (J1), serta 5 V dan 3,3 V. Bip sebentar karena C1 sedang terisi masih wajar.
- Bip antara pin GND di sisi kiri dan kanan soket ESP32.
- Bip dari tiap pin soket ke header-nya: D23 → H4 IN, D25 → H7 IN, D4 → H1 DATA, D21 → H3 SDA, D22 → H3 SCL, D13 → H5 DQ, D26 → H6 TRIG, D34 → H10 A, dan Q1 C → buzzer −.
- Tidak bip dari pin sinyal mana pun di soket ke GND.
- Mode ohm: sekitar 220 Ω dari D16 ke H2 G dan dari D32 ke H9 R, sekitar 1 kΩ dari H6 ECHO ke D27.

**B. Daya 12 V menyala, ESP32 masih dilepas, multimeter mode tegangan DC**

- 5,0 V (4,9–5,1 V) di VIN serta di pin 5 V pada H3, H4, H6, H7, dan buzzer +.
- 0 V di pin 3V3 soket (normal: 3,3 V berasal dari ESP32).

**C. ESP32 dipasang di soket, dengan konektor USB menghadap ke tepi atas**

- Sekitar 3,3 V di pin 3V3 pada H1, H5, dan H10.
- Upload [`uji_perangkat`](../firmware/uji_perangkat/uji_perangkat.ino) dan uji relay tanpa pompa (menu 5 dan 6). Saat H4 IN atau H7 IN bernilai 0 V, relay harus klik menyala; saat 3,3 V, relay harus lepas. Kedua relay harus tetap mati ketika ESP32 baru menyala dan setelah reset. Jika relay bekerja terbalik, ubah `RELAY_AKTIF_LOW` menjadi `false` di `konfigurasi.h` dan di sketch uji.
- Sambungkan relay, sensor, dan LCD satu per satu, lalu cek hasilnya setiap kali menambah satu komponen.
- Ukur jalur SDA LCD seperti dijelaskan di atas.

Kebiasaan aman saat mengukur: tes bip hanya saat daya mati; sentuhkan satu pin per probe; jepit probe hitam ke GND supaya satu tangan bebas; lepas ESP32 dan sensor untuk tes yang berisiko; panaskan ulang sambungan solder yang terlihat kusam, karena bisa jadi hanya tampak menempel (cold joint). Jika buzzer berbunyi saat probe menyentuh kaki B dan C Q1 bersamaan, itu wajar: probe menyambung kedua kaki tersebut sehingga Q1 menyala.
