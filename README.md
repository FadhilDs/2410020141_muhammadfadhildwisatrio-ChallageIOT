# Sistem Kontrol Jarak Jauh dengan Node-RED + EMQX + Wokwi

Challenge Pertemuan 10: mengintegrasikan **Node-RED Dashboard** sebagai antarmuka kontrol jarak jauh dengan perangkat IoT simulasi (**ESP32 di Wokwi**) melalui broker MQTT **EMQX**. Sistem menerapkan komunikasi dua arah: *uplink* (monitoring suhu) dan *downlink* (kontrol aktuator), lengkap dengan *feedback* status dari perangkat.

| | |
|---|---|
| **Nama** | Muhammad Fadhil Dwi Satrio |
| **NIM** | 2410020141 |
| **Broker** | `broker.emqx.io:1883` (publik, tanpa TLS) |
| **Simulator** | [Wokwi](https://wokwi.com) |
| **Link project Wokwi** | https://wokwi.com/projects/482026283154672641 |

---

## Fitur

- Monitoring suhu dari sensor **DHT22**, dikirim setiap **5 detik**.
- Tampilan suhu di **gauge** (0-50 °C) dan **grafik riwayat 10 menit**.
- Kontrol **relay** ON/OFF dari dashboard (`ui_switch`).
- Kontrol kecerahan LED dengan **PWM 0-255** (`ui_slider`).
- **Feedback status**: ESP32 mengirim balik status relay dan PWM, lalu ditampilkan di dashboard.
- Status perangkat **online/offline** memakai MQTT *Last Will and Testament*.
- **Alarm suhu**: ESP32 mengirim pesan ke topik alarm saat suhu > 35 °C.
- Reconnect otomatis untuk WiFi dan MQTT, serta client ID acak agar tidak bentrok di broker publik.

## Arsitektur Sistem

```mermaid
flowchart LR
    subgraph Wokwi["Wokwi (simulasi)"]
        DHT[DHT22<br/>GPIO 15]
        ESP[ESP32]
        RLY[Relay<br/>GPIO 26]
        LED[LED PWM<br/>GPIO 2]
        DHT --> ESP
        ESP --> RLY
        ESP --> LED
    end

    BROKER[(Broker MQTT<br/>broker.emqx.io:1883)]

    subgraph NR["Node-RED + Dashboard"]
        GAUGE[Gauge + Grafik suhu]
        SW[Switch relay]
        SL[Slider PWM]
        TXT[Teks status]
    end

    ESP -- "uplink: suhu, status, alarm" --> BROKER
    BROKER -- "uplink" --> GAUGE
    BROKER -- "feedback" --> TXT
    SW -- "downlink: ON/OFF" --> BROKER
    SL -- "downlink: 0-255" --> BROKER
    BROKER -- "downlink" --> ESP
```

## Daftar Topik MQTT

Semua topik memakai prefiks `iot/2410020141/`.

| Fungsi | Topik | Arah | Payload |
|---|---|---|---|
| Suhu | `iot/2410020141/sensor/suhu` | ESP32 → Node-RED | angka, mis. `28.5` |
| Kontrol relay | `iot/2410020141/aktuator/relay` | Node-RED → ESP32 | `ON` / `OFF` |
| Status relay | `iot/2410020141/status/relay` | ESP32 → Node-RED | `ON` / `OFF` |
| Kontrol PWM | `iot/2410020141/aktuator/pwm` | Node-RED → ESP32 | `0` - `255` |
| Status PWM | `iot/2410020141/status/pwm` | ESP32 → Node-RED | `0` - `255` |
| Status perangkat | `iot/2410020141/status/online` | ESP32 → Node-RED | `online` / `offline` |
| Alarm suhu | `iot/2410020141/alarm/suhu` | ESP32 → broker | `ALARM: 36.5` (suhu > 35 °C) |

## Perangkat Keras (Simulasi Wokwi)

| Komponen | Pin ESP32 |
|---|---|
| DHT22 (SDA/data) | GPIO 15 |
| Modul relay (lampu) | GPIO 26 |
| LED biru (PWM) | GPIO 2 (lewat resistor) |

## Struktur Repository

```
.
├── esp32/
│   └── esp32_kontrol.ino      # Sketch ESP32 (Arduino)
├── no-red/
│   ├── flow.json              # Flow Node-RED (import langsung)
│   └── setting.js             # Konfigurasi Node-RED
├── screenshot/
│   ├── Dashboard-suhu.png     # Tampilan dashboard
│   ├── Node-red.png           # Flow di editor Node-RED
│   └── WOKWI.png              # Simulasi Wokwi + Serial Monitor
├── video/
│   └── 2026-11-29 20-55-39.mp4  # Video demo
└── README.md
```

## Cara Menjalankan

### 1. Wokwi (ESP32)

1. Buat project baru di [wokwi.com](https://wokwi.com) dengan template **ESP32 (Arduino)**.
2. Salin isi `esp32/esp32_kontrol.ino` ke tab `sketch.ino`.
3. Isi tab `libraries.txt`:
   ```
   PubSubClient
   DHT sensor library
   ```
4. Rangkai komponen sesuai tabel pin di atas, lalu klik **Start**.
5. Pastikan Serial Monitor menampilkan `WiFi terhubung`, `Menghubungkan MQTT broker.emqx.io OK`, lalu `Suhu xx.x C -> ...` setiap 5 detik.

### 2. Node-RED

1. Pastikan [Node.js](https://nodejs.org) sudah terpasang, lalu install dan jalankan Node-RED:
   ```bash
   npm install -g --unsafe-perm node-red
   node-red
   ```
2. Buka `http://localhost:1880`, lalu pasang **node-red-dashboard** lewat *Menu → Manage palette → Install*.
3. Import flow lewat *Menu → Import → select a file*, pilih `no-red/flow.json`, lalu klik **Deploy**.
4. Buka dashboard di `http://localhost:1880/ui`.

### 3. Pengujian

- Ubah suhu pada komponen DHT22 di Wokwi, gauge dan grafik harus ikut berubah.
- Nyalakan/matikan switch relay, relay di Wokwi berubah dan teks status ikut berubah.
- Geser slider PWM, kecerahan LED berubah dan teks status PWM ikut berubah.
- Naikkan suhu di atas 35 °C, Serial Monitor menampilkan `ALARM: ...`.
- Gunakan [MQTT Explorer](https://mqtt-explorer.com) (`broker.emqx.io:1883`) untuk memverifikasi semua topik di bawah `iot/2410020141/`.

## Screenshot

**Dashboard Node-RED**

![Dashboard](<img width="1363" height="599" alt="Dashboard-suhu" src="https://github.com/user-attachments/assets/056f2455-197f-49e4-a9dc-aca9c05d70d0" />
)

**Flow Node-RED**

![Flow Node-RED](<img width="1364" height="600" alt="Node-red" src="https://github.com/user-attachments/assets/a2142d38-8c0e-47b1-816c-03935fea0ad2" />
)

**Simulasi Wokwi dan Serial Monitor**

![Wokwi](<img width="1363" height="599" alt="Dashboard-suhu" src="https://github.com/user-attachments/assets/17e69a0a-3292-4de2-8af0-8a6e8e9d63b9" />
)

## Video Demo

[Tonton video demo](demo_Control.mp4) (maks. 2 menit): suhu berubah di dashboard, switch ON lalu perangkat menyala, switch OFF lalu padam.

## Kendala dan Solusi

| Kendala | Solusi |
|---|---|
| Error `PubSubClient.h: No such file or directory` | Tambahkan `PubSubClient` dan `DHT sensor library` di `libraries.txt`. |
| Project dibuat dengan template ESP-IDF (`main.c`), sehingga sketch Arduino tidak dijalankan | Buat project baru dengan template ESP32 **Arduino**. |
| WiFi Wokwi lama tersambung (timeout) | Gunakan channel 6 pada `WiFi.begin("Wokwi-GUEST", "", 6)` dan tambahkan retry otomatis. |
| MQTT putus-sambung berulang | Client ID dibuat acak dengan `esp_random()`, keepalive 60 detik, dan menutup simulasi Wokwi lain yang memakai ID sama. |

## Teknologi

- ESP32 (Arduino framework), library **PubSubClient** dan **DHT sensor library**
- **Node-RED** dengan **node-red-dashboard**
- Broker MQTT publik **EMQX**
- Simulator **Wokwi**

## Lisensi

Dibuat untuk keperluan tugas kuliah.
