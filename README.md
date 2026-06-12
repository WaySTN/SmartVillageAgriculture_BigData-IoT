# Smart Village Agriculture IoT

Sistem monitoring dan irigasi tanaman otomatis berbasis IoT untuk studi kasus **Smart Village Agriculture**. Project ini menggunakan **ESP32 virtual di Wokwi**, mengirim telemetry ke **ThingsBoard Cloud** melalui MQTT, menampilkan dashboard monitoring, membuat alarm tanah kering, dan mengirim notifikasi Telegram.

Project ini dibuat untuk final project UAS mata kuliah **Big Data dan Internet of Things**.

## Public Dashboard

Dashboard ThingsBoard dapat diakses melalui link berikut:

```text
https://thingsboard.cloud/dashboard/e0f90820-640f-11f1-85a3-7f815107dff5?publicId=b8549220-64e3-11f1-8797-0936777895d2
```

Catatan: public dashboard digunakan untuk demo dan dokumentasi. Setelah penilaian selesai, akses public sebaiknya dinonaktifkan.

## Fitur

- Simulasi ESP32 DevKit menggunakan Wokwi.
- Pembacaan suhu dan kelembaban udara menggunakan DHT22.
- Simulasi kelembaban tanah menggunakan potentiometer.
- Indikator status lahan menggunakan LED hijau, kuning, dan merah.
- Simulasi pompa air menggunakan LED biru.
- Alarm lokal menggunakan buzzer.
- Koneksi WiFi virtual menggunakan `Wokwi-GUEST`.
- Publish telemetry ke ThingsBoard Cloud menggunakan MQTT.
- Dashboard real-time dan historis di ThingsBoard.
- Alarm `TANAH_KERING` saat soil moisture kurang dari 30 persen.
- Notifikasi Telegram saat alarm aktif dan saat kondisi kembali normal.

## Arsitektur Sistem

```text
DHT22 + Potentiometer
        |
        v
ESP32 Virtual Wokwi
        |
        v
WiFi Wokwi-GUEST
        |
        v
MQTT Publish
        |
        v
ThingsBoard Cloud
        |
        +--> Dashboard Monitoring
        +--> Alarm TANAH_KERING
        +--> Telegram Notification
```

## Komponen Virtual

| Komponen | Fungsi |
|---|---|
| ESP32 DevKit | Mikrokontroler utama |
| DHT22 | Sensor suhu dan kelembaban udara |
| Potentiometer | Simulasi sensor kelembaban tanah |
| LED hijau | Status `NORMAL` |
| LED kuning | Status `WARNING` |
| LED merah | Status `DRY` |
| LED biru | Simulasi pompa air aktif |
| Buzzer | Alarm lokal saat tanah kering |

## Pin ESP32

| Komponen | Pin ESP32 |
|---|---:|
| DHT22 data | GPIO15 |
| Potentiometer SIG | GPIO34 |
| LED hijau | GPIO25 |
| LED kuning | GPIO26 |
| LED merah | GPIO27 |
| LED biru pompa | GPIO14 |
| Buzzer | GPIO13 |

## Threshold Status Tanah

| Soil Moisture | Status | Output |
|---:|---|---|
| `> 50%` | `NORMAL` | LED hijau ON, pompa OFF, buzzer OFF |
| `30-50%` | `WARNING` | LED kuning ON, pompa OFF, buzzer OFF |
| `< 30%` | `DRY` | LED merah ON, pompa ON, buzzer ON |

## Telemetry ThingsBoard

ESP32 mengirim telemetry ke topic MQTT:

```text
v1/devices/me/telemetry
```

Field telemetry:

| Field | Keterangan |
|---|---|
| `temperature` | Suhu udara |
| `humidity` | Kelembaban udara |
| `soil_moisture` | Kelembaban tanah dalam persen |
| `soil_status` | `NORMAL`, `WARNING`, atau `DRY` |
| `pump_status` | `ON` atau `OFF` |
| `alert_status` | `true` jika alert aktif |
| `device` | Nama device |

Contoh payload:

```json
{
  "temperature": 24,
  "humidity": 40,
  "soil_moisture": 5,
  "soil_status": "DRY",
  "pump_status": "ON",
  "alert_status": true,
  "device": "SmartVillage_Node1"
}
```

## Struktur Project

```text
.
|-- src/
|   |-- main.cpp
|   |-- secrets.example.h
|   |-- secrets.h              # ignored, jangan di-push
|-- docs/
|   |-- screenshots/
|-- diagram.json
|-- libraries.txt
|-- platformio.ini
|-- wokwi.toml
|-- sketch.ino
|-- README.md
|-- .gitignore
```

## Prasyarat

Install extension VS Code:

1. **PlatformIO IDE**
2. **Wokwi Simulator**

Akun yang digunakan:

1. Wokwi
2. ThingsBoard Cloud
3. Telegram Bot dari BotFather

## Setup Credential

Credential asli tidak disimpan di repository.

Buat file lokal:

```text
src/secrets.h
```

Isi berdasarkan contoh:

```cpp
#ifndef SECRETS_H
#define SECRETS_H

#define THINGSBOARD_TOKEN "GANTI_DENGAN_TOKEN_THINGSBOARD"

#endif
```

File `src/secrets.h` sudah masuk `.gitignore`, sehingga tidak ikut ter-push ke repository.

## Setup ThingsBoard

1. Buka ThingsBoard Cloud.
2. Buat device dengan nama:

```text
SmartVillage_Node1
```

3. Salin access token device.
4. Masukkan token ke `src/secrets.h`.
5. Pastikan MQTT menggunakan:

```text
Host  : thingsboard.cloud
Port  : 1883
Topic : v1/devices/me/telemetry
```

## Setup Telegram

Telegram dibuat melalui BotFather. Bot token tidak disimpan di repository.

Alur notifikasi:

```text
Alarm TANAH_KERING di ThingsBoard
        |
        v
Rule Chain ThingsBoard
        |
        v
Telegram Bot API
```

Notifikasi dikirim saat:

1. Alarm `TANAH_KERING` dibuat.
2. Alarm `TANAH_KERING` clear dan kondisi lahan kembali normal.

## Cara Menjalankan di VS Code

1. Buka folder project ini di VS Code.
2. Pastikan file `src/secrets.h` sudah dibuat.
3. Jalankan **PlatformIO: Build**.

Alternatif:

```text
PlatformIO sidebar -> PROJECT TASKS -> esp32dev -> General -> Build
```

4. Pastikan file build muncul:

```text
.pio/build/esp32dev/firmware.bin
.pio/build/esp32dev/firmware.elf
```

5. Jalankan **Wokwi: Start Simulator**.
6. Buka Wokwi Terminal atau Serial Monitor.
7. Pastikan output menunjukkan:

```text
WiFi Status     : CONNECTED
MQTT Status     : CONNECTED
[Publish] BERHASIL terkirim ke ThingsBoard
```

Jika muncul error:

```text
firmware binary not found
```

jalankan **PlatformIO: Build** terlebih dahulu.

## Skenario Pengujian

### 1. Kondisi NORMAL

Geser potentiometer hingga soil moisture lebih dari 50 persen.

Hasil:

```text
soil_status  = NORMAL
pump_status  = OFF
alert_status = false
```

LED hijau menyala.

### 2. Kondisi WARNING

Geser potentiometer ke rentang 30 sampai 50 persen.

Hasil:

```text
soil_status  = WARNING
pump_status  = OFF
alert_status = false
```

LED kuning menyala.

### 3. Kondisi DRY

Geser potentiometer hingga soil moisture kurang dari 30 persen.

Hasil:

```text
soil_status  = DRY
pump_status  = ON
alert_status = true
```

LED merah, buzzer, dan LED biru pompa aktif. ThingsBoard membuat alarm `TANAH_KERING` dan Telegram menerima notifikasi alert.

### 4. Kondisi Normal Kembali

Geser potentiometer hingga soil moisture minimal 50 persen.

Hasil:

```text
soil_status  = NORMAL
pump_status  = OFF
alert_status = false
```

Alarm ThingsBoard clear dan Telegram menerima notifikasi normal kembali.

## Dokumentasi Screenshot

Screenshot pengujian disimpan di:

```text
docs/screenshots/
```

Daftar screenshot:

| File | Keterangan |
|---|---|
| `01-wokwi-circuit.png` | Rangkaian Wokwi |
| `02-serial-normal.png` | Kondisi normal |
| `03-serial-warning.png` | Kondisi warning |
| `04-serial-dry.png` | Kondisi dry |
| `05-thingsboard-latest-telemetry.png` | Latest telemetry |
| `06-dashboard-normal.png` | Dashboard normal |
| `07-dashboard-dry.png` | Dashboard dry |
| `08-alarm-active.png` | Alarm aktif |
| `09-alarm-cleared.png` | Alarm clear |
| `10-telegram-alert.png` | Telegram alert |
| `11-telegram-normal.png` | Telegram normal |
| `12-dashboard-public-link.png` | Public dashboard link |
| `13-line-chart-historical.png` | Data historis |

## Keamanan

Sebelum push ke repository publik, pastikan:

1. Jangan commit `src/secrets.h`.
2. Jangan commit token ThingsBoard.
3. Jangan commit token Telegram Bot.
4. Jangan menampilkan token pada screenshot.
5. Matikan public dashboard setelah demo jika tidak diperlukan.

File yang sudah di-ignore:

```text
.pio/
.vscode/
src/secrets.h
```

## Troubleshooting

### PlatformIO Build Tidak Muncul

Reload VS Code, lalu buka folder project dari root yang berisi `platformio.ini`.

### Wokwi Firmware Not Found

Jalankan PlatformIO Build terlebih dahulu sampai `.pio/build/esp32dev/firmware.bin` terbentuk.

### MQTT Disconnected

Cek:

1. Token ThingsBoard di `src/secrets.h`.
2. Host `thingsboard.cloud`.
3. Port `1883`.
4. Device masih aktif di ThingsBoard.

### Telemetry Tidak Masuk Dashboard

Cek tab Latest Telemetry pada device `SmartVillage_Node1`. Jika telemetry muncul di sana, masalahnya ada pada datasource atau entity alias dashboard.

### Telegram Tidak Terkirim

Cek:

1. Bot token Telegram pada Rule Chain ThingsBoard.
2. `chat_id` Telegram.
3. Relation Rule Chain untuk `Alarm Created` dan `Alarm Cleared`.
4. Alarm harus dibuat baru agar trigger Telegram berjalan.

## Referensi

- Wokwi Documentation: https://docs.wokwi.com/
- ThingsBoard MQTT API: https://thingsboard.io/docs/reference/mqtt-api/
- ThingsBoard Dashboards: https://thingsboard.io/docs/user-guide/dashboards/
- ThingsBoard Alarm Rules: https://thingsboard.io/docs/user-guide/alarm-rules/
- Telegram Bot API: https://core.telegram.org/bots/api

