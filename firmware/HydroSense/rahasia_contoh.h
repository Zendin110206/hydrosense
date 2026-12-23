/*
 * rahasia_contoh.h
 *
 * Cara pakai:
 *   1. Salin file ini dan beri nama rahasia.h (di folder yang sama).
 *   2. Isi nama dan password WiFi.
 *   3. Token Telegram dan URL Google Sheets boleh dikosongkan dulu.
 *      Selama kosong, fitur tersebut otomatis tidak dijalankan.
 *
 * rahasia.h tidak ikut diunggah ke GitHub (lihat .gitignore),
 * jadi password dan token tidak tersebar.
 */
#pragma once

#define WIFI_SSID "NAMA_WIFI"
#define WIFI_PASSWORD "PASSWORD_WIFI"

// WiFi cadangan, misalnya hotspot HP. Dipakai saat WiFi utama tidak ada.
#define WIFI_SSID_2 "NAMA_HOTSPOT"
#define WIFI_PASSWORD_2 "PASSWORD_HOTSPOT"

// Telegram: token dari @BotFather dan chat id penerima.
#define TELEGRAM_BOT_TOKEN ""
#define TELEGRAM_CHAT_ID ""

// Google Sheets: URL web app Apps Script (berakhiran /exec) dan token yang sama
// dengan Script Properties SHEETS_TOKEN di Apps Script.
#define SHEETS_URL ""
#define SHEETS_TOKEN ""
