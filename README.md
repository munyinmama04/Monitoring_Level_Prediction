# IoT-Based Flood Monitoring and Early Warning System

Sistem peringatan dini banjir berbasis IoT (ESP32 & Firebase) dengan analisis prediktif dan deteksi anomali.

## Identitas Proyek

| Keterangan | Detail |
|---|---|
| Nama | Haamid Ahmad Saragih |
| NIM | 201012520025 |

## Arsitektur Sistem

Sistem menggunakan pendekatan *layered architecture* yang terdiri dari tiga lapisan utama:

```
┌─────────────────────────────────────────────────────────┐
│  LAPISAN PERANGKAT (EDGE LAYER)                         │
│                                                         │
│  [ HC-SR04 ] ── ultrasonik ──▶ [ ESP32 ]                │
│                                │                        │
│                                ├─ filter median (5×)    │
│                                └─ koreksi linier        │
└─────────────────────────────┬───────────────────────────┘
                              │ WiFi / HTTPS (tiap 3 detik)
                              ▼
┌─────────────────────────────────────────────────────────┐
│  LAPISAN CLOUD (SERVER LAYER)                           │
│                                                         │
│              Firebase Realtime Database                 │
│                                                         │
│     /latest (overwrite, real-time)                      │
│     /readings (push, time-series)                       │
└─────────────────────────────┬───────────────────────────┘
                              │ WebSocket push
                              ▼
┌─────────────────────────────────────────────────────────┐
│  LAPISAN APLIKASI (CLIENT LAYER)                        │
│                                                         │
│           Dashboard SPA (HTML / CSS / JS)               │
│                                                         │
│     Klasifikasi · Prediksi AI · Deteksi Anomali         │
└─────────────────────────────────────────────────────────┘
```

**Lapisan Perangkat** — ESP32 mengakuisisi data dari HC-SR04 dengan filter median 5× pembacaan (jeda 30 ms) dan koreksi linier (*offset* +1,5 cm). Data ditransmisikan setiap 3 detik ke Firebase menggunakan *Anonymous Sign-in*.

**Lapisan *Cloud*** — Firebase RTDB menyimpan data pada dua *endpoint*: `/latest` untuk pemantauan *real-time* dan `/readings` sebagai deret waktu historis.

**Lapisan Aplikasi** — Dashboard SPA menerima pembaruan asinkron via *WebSocket push* dan menjalankan algoritma AI pada sisi klien.

### Pemetaan Pin

| HC-SR04 | ESP32 |
|---|---|
| VCC | VIN (5V) |
| GND | GND |
| TRIG | GPIO 5 |
| ECHO | GPIO 18 |

## Fitur Sistem

1. Pemantauan *real-time* dengan pembaruan setiap 3 detik via Firebase RTDB.
2. Visualisasi penampang sungai dinamis dengan indikator status risiko.
3. Klasifikasi otomatis: Normal / Siaga / Bahaya berdasarkan ambang batas yang dapat dikalibrasi OTA.
4. Prediksi elevasi air menggunakan Regresi Linear OLS pada sisi klien.
5. Deteksi anomali data berbasis *Z-score* dan *spike detection*.
6. Grafik deret waktu (1 jam hingga 7 hari) dengan fitur ekspor CSV.
7. Kalibrasi *Over-The-Air* (OTA) untuk referensi sensor dan ambang batas.

## Hasil Implementasi

### Kalibrasi Sensor

Kalibrasi empiris pada tiga titik acuan (10, 15, 20 cm) mengidentifikasi galat sistematis sebesar −1,5 cm. Model koreksi linier yang diterapkan pada firmware:

```
jarak_terkalibrasi = (jarak_mentah × 1,000) + 1,5 cm
```

Hasil pengujian menunjukkan galat akhir 0,00% pada rentang operasional.

### Klasifikasi Status Risiko

| Status | Kondisi | Indikator |
|---|---|---|
| NORMAL | h < θ_N | Hijau |
| SIAGA | θ_N ≤ h < θ_S | Oranye |
| BAHAYA | h ≥ θ_B | Merah |

Keterangan: h = kedalaman air; θ_N, θ_S, θ_B = ambang batas Normal, Siaga, dan Bahaya.

### Algoritma Kecerdasan Buatan

Dua algoritma ringan dieksekusi pada sisi klien menggunakan JavaScript:
- **Regresi Linear OLS** — memproyeksikan tren elevasi dan mengestimasi waktu pencapaian ambang batas kritis.
- **Z-score + Spike Detection** — menandai data anomali (z > 3 atau lonjakan > 25 cm) untuk audit sensor.
