# Sistem Peringatan Banjir (ESP32 + HC-SR04 + Firebase)

Monitoring ketinggian air sungai secara realtime. ESP32 mengukur jarak sensor ke permukaan air dan mengirimnya ke Firebase Realtime Database. Dashboard web menghitung kedalaman, status (Normal / Siaga / Bahaya), prediksi kenaikan, dan membunyikan alarm.

## Isi repo
| File | Fungsi |
|---|---|
| `index.html` | Dashboard web (satu file, bisa dibuka langsung atau lewat GitHub Pages) |
| `Monitoring_Level_Prediction_Firebase/*.ino` | Firmware ESP32 |
| `firebase-rules.json` | Aturan keamanan Realtime Database |

## Perangkat keras
| HC-SR04 | ESP32 |
|---|---|
| VCC | 5V (VIN) |
| GND | GND |
| TRIG | GPIO 5 |
| ECHO | GPIO 18 (gunakan pembagi tegangan 5V ke 3,3V) |

## Setup
1. **Firebase**: buat project, aktifkan *Realtime Database* dan *Authentication → Anonymous*. Tempel isi `firebase-rules.json` di tab Rules.
2. **Arduino IDE**: pasang board *esp32 by Espressif* (disarankan 2.0.17) dan library *Firebase Arduino Client Library for ESP8266 and ESP32* (Mobizt).
3. Buka file `.ino`, isi `WIFI_SSID` dan `WIFI_PASSWORD`, lalu upload ke ESP32. Serial Monitor 115200 baud.
4. Buka `index.html` (atau halaman GitHub Pages) untuk melihat dashboard.

## Kalibrasi (di dashboard, tab Pengaturan)
ESP32 hanya mengirim jarak sensor ke air. Kedalaman = tinggi sensor dari dasar - jarak.
- Isi **tinggi sensor dari dasar** (atau klik "Gunakan Pembacaan Terakhir" saat sungai kosong).
- Isi batas **Normal**, **Siaga**, **Bahaya** (Bahaya = puncak tanggul).

Status: kedalaman di bawah batas Normal = Normal, sampai batas Siaga = Siaga, di atasnya = Bahaya.

## Struktur data Firebase
- `/latest` : `{ d: jarak_cm, ts: waktu_server }` (ditimpa tiap kirim)
- `/readings/<id>` : data yang sama, sebagai riwayat

## Catatan keamanan
Jangan commit password WiFi asli. API key Firebase web memang publik; keamanan ada pada aturan database.
