"""Membuat sketch Wokwi dari firmware/HydroSense.

Pemakaian (jalankan dari folder utama repositori):

    python tools/buat_sketch_wokwi.py           menulis simulation/wokwi/sketch/sketch.ino
    python tools/buat_sketch_wokwi.py --check   hanya memeriksa; gagal jika sketch tertinggal

Semua tab firmware digabung menjadi satu file dengan urutan yang sama seperti
Arduino IDE. Nilai yang diganti hanya untuk simulasi:

  - DEVICE_ID diberi akhiran -wokwi, supaya topik MQTT tidak bentrok dengan alat asli
  - relay aktif HIGH, sesuai modul relay di Wokwi
  - jarak penuh/kosong 5/30 cm dan toleransi 1 cm, sesuai tandon simulasi
  - WiFi Wokwi-GUEST; Telegram dan Google Sheets dikosongkan

Firmware asli tidak diubah. Skrip ini hanya memakai pustaka standar Python 3.
"""

import argparse
import re
import sys
from pathlib import Path

AKAR = Path(__file__).resolve().parent.parent
SUMBER = AKAR / "firmware" / "HydroSense"
TUJUAN = AKAR / "simulation" / "wokwi" / "sketch" / "sketch.ino"

# Tab lain digabung setelah HydroSense.ino, urut abjad seperti di Arduino IDE.
TAB_LAIN = ["jaringan.ino", "layanan.ino", "pompa.ino", "sensor.ino", "status.ino", "tampilan.ino"]

PENGGANTI_KONFIGURASI = {
    r'#define DEVICE_ID "([^"]+)"': r'#define DEVICE_ID "\1-wokwi"',
    r"const bool RELAY_AKTIF_LOW = true;":
        "const bool RELAY_AKTIF_LOW = false;  // relay Wokwi aktif HIGH",
    r"const float JARAK_PENUH_CM = [\d.]+;":
        "const float JARAK_PENUH_CM = 5.0;    // tandon simulasi",
    r"const float JARAK_KOSONG_CM = [\d.]+;":
        "const float JARAK_KOSONG_CM = 30.0;  // tandon simulasi",
    r"const float TOLERANSI_JARAK_CM = [\d.]+;":
        "const float TOLERANSI_JARAK_CM = 1.0;",
}

PENGATURAN_JARINGAN = (
    '#define WIFI_SSID "Wokwi-GUEST"\n'
    '#define WIFI_PASSWORD ""\n'
    '#define WIFI_SSID_2 "Wokwi-GUEST"\n'
    '#define WIFI_PASSWORD_2 ""\n'
    '#define TELEGRAM_BOT_TOKEN ""\n'
    '#define TELEGRAM_CHAT_ID ""\n'
    '#define SHEETS_URL ""\n'
    '#define SHEETS_TOKEN ""\n'
)


def baca(nama):
    # read_text() mengubah akhir baris CRLF menjadi LF.
    return (SUMBER / nama).read_text(encoding="utf-8")


def konfigurasi_simulasi():
    teks = baca("konfigurasi.h").replace("#pragma once", "")
    for pola, pengganti in PENGGANTI_KONFIGURASI.items():
        teks, jumlah = re.subn(pola, pengganti, teks)
        if jumlah != 1:
            sys.exit(f"Pola tidak ditemukan tepat satu kali di konfigurasi.h: {pola}")
    return teks


def buat_sketch():
    utama = baca("HydroSense.ino").replace('#include "konfigurasi.h"', konfigurasi_simulasi())

    # Bagian yang memilih rahasia.h diganti pengaturan simulasi. rahasia.h tidak pernah dibaca.
    awal = utama.index('#if __has_include("rahasia.h")')
    akhir = utama.index("#endif", awal) + len("#endif")
    utama = utama[:awal] + PENGATURAN_JARINGAN + utama[akhir:]

    utama = utama.replace(
        " * Board:",
        " * VERSI WOKWI: dibuat otomatis dari firmware/HydroSense, jangan diedit langsung.\n * Board:",
        1,
    )
    return "\n\n".join([utama] + [baca(nama) for nama in TAB_LAIN])


def main():
    parser = argparse.ArgumentParser(description="Membuat atau memeriksa sketch Wokwi HydroSense.")
    parser.add_argument("--check", action="store_true", help="periksa saja, jangan menulis file")
    opsi = parser.parse_args()

    isi = buat_sketch()
    lokasi = TUJUAN.relative_to(AKAR).as_posix()

    if opsi.check:
        if not TUJUAN.is_file() or TUJUAN.read_text(encoding="utf-8") != isi:
            sys.exit(f"{lokasi} tidak sama dengan firmware. Jalankan: python tools/buat_sketch_wokwi.py")
        print(f"{lokasi} sudah sama dengan firmware.")
        return

    TUJUAN.parent.mkdir(parents=True, exist_ok=True)
    TUJUAN.write_bytes(isi.encode("utf-8"))
    print(f"{lokasi} ditulis.")


if __name__ == "__main__":
    main()
