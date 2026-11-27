# Smart Home IoT Monitoring and Control System

A small end-to-end IoT system: an ESP32 reads environment and safety sensors and publishes them over MQTT; a Python collector stores the readings in MongoDB; a FastAPI backend serves the data and sends commands back; and a web dashboard shows live values and controls a relay and a buzzer. The whole backend runs with Docker Compose.

*Course mini project, 2026. A Thai user/developer manual follows below.*

## Architecture

```text
Sensors -> ESP32 --MQTT--> Mosquitto broker --> Collector --> MongoDB
                                  ^                              |
                                  |                              v
ESP32 <--MQTT-- FastAPI  <------- Dashboard (web) <------- FastAPI (REST)
(relay / buzzer)   (commands)
```

| Service | Role | Port |
|---|---|---|
| `mqtt` (Mosquitto) | MQTT broker | 1883 |
| `mongodb` | Stores sensor readings (`smarthome.sensor_data`) | 27017 |
| `collector` | Subscribes to MQTT, validates and stores data | - |
| `api` (FastAPI) | REST API for data and actuator commands | 8000 |
| `dashboard` (nginx) | Static web dashboard | 8080 |

## Features

- Temperature and humidity (DHT11), motion/object (IR), flame, and light level (LDR) monitoring
- Relay and buzzer control from the dashboard (ON / OFF via REST + MQTT)
- ESP32 AUTO mode: the relay turns on when the IR sensor detects a person and the room is dark (LDR thresholds); flame detection triggers the buzzer/LED alarm. Sending ON/OFF puts the output into MANUAL mode
- The ESP32 publishes a reading every 2 seconds; the collector validates each MQTT message (required fields and types) before saving it
- One-command start with Docker Compose

## Quick start

Requirements: Docker with Docker Compose.

```bash
docker compose build
docker compose up -d
docker compose ps
```

- Dashboard: http://localhost:8080
- API: http://localhost:8000 (health check: `/api/health`)
- Stop: `docker compose down`

### ESP32 setup

1. Open `esp32/smart_home_iot/smart_home_iot.ino` in the Arduino IDE (ESP32 board support, libraries: PubSubClient and the DHT sensor library).
2. Edit the placeholders at the top of the file: `WIFI_SSID`, `WIFI_PASSWORD`, `MQTT_SERVER` (IP address of the machine running Docker).
3. Do not commit your real Wi-Fi credentials.
4. Upload the sketch to the ESP32.

## API

| Method | Endpoint | Description |
|---|---|---|
| GET | `/` | API check |
| GET | `/api/health` | API and database health |
| GET | `/api/sensors/latest` | Latest sensor reading |
| GET | `/api/sensors` | Sensor readings (`limit` query parameter) |
| POST | `/api/command` | Send relay / buzzer command (`ON` / `OFF`) |

MQTT topics: `smarthome/sensor/data` (ESP32 to collector) and `smarthome/command` (API to ESP32). Payload formats are in the Thai manual below.

## Hardware

ESP32, DHT11, IR obstacle sensor (LM393), flame sensor, LDR module, 1-channel 5 V relay module, buzzer + LED alarm module. Pin mapping: DHT11 GPIO 4, IR GPIO 27, flame GPIO 25, LDR GPIO 34, relay GPIO 26, buzzer GPIO 33.

## Known limitations

- The dashboard and API only send `ON` / `OFF`. The firmware also accepts an `AUTO` command over MQTT to return an output to AUTO mode, but the API does not expose it yet.
- For local/demo use only: the MQTT broker allows anonymous connections, MongoDB port 27017 is published, and the dashboard calls `http://localhost:8000`. Add authentication and TLS before any real deployment.
- The ESP32 waits indefinitely for Wi-Fi at start-up (no timeout).
- No automated tests.

## Contributors

- Firmware, backend (collector, API), dashboard and Docker setup: Wimonsiri Chauybumrung
- Hardware wiring: teammate

## Project structure

```text
smart-home-iot/
├── docker-compose.yml
├── mqtt/mosquitto.conf
├── collector/   (collector.py, Dockerfile, requirements.txt)
├── api/         (main.py, Dockerfile, requirements.txt)
├── dashboard/   (index.html, Dockerfile)
└── esp32/smart_home_iot/smart_home_iot.ino
```

---

## คู่มือภาษาไทย (Thai manual)

ระบบบ้านอัจฉริยะที่ใช้ ESP32 เป็นตัวควบคุมหลัก รับข้อมูลจาก Sensor ผ่าน Wi-Fi และ MQTT ส่งข้อมูลไปยัง Docker Server เพื่อจัดเก็บใน MongoDB และแสดงผลผ่าน Web Dashboard รวมถึงสามารถส่งคำสั่งจาก Dashboard กลับไปควบคุม Relay และ Buzzer ผ่าน MQTT ได้

---

## User Manual

### 1. System Overview

ระบบ Smart Home IoT สำหรับตรวจวัดสภาพแวดล้อมและความปลอดภัยภายในบ้าน โดยใช้ ESP32 เชื่อมต่อกับ Sensor ได้แก่ DHT11, IR Sensor, Flame Sensor และ LDR

ระบบสามารถส่งข้อมูล Sensor ผ่าน Wi-Fi และ MQTT ไปยัง Server ซึ่งทำงานด้วย Docker จากนั้น Collector จะนำข้อมูลไปจัดเก็บใน MongoDB และ FastAPI จะให้บริการข้อมูลแก่ Web Dashboard

นอกจากนี้ ผู้ใช้สามารถควบคุม Relay และ Buzzer จาก Dashboard และระบบสามารถทำงานแบบ AUTO / MANUAL ได้

### 2. Features

- **Environment Monitoring:** ตรวจวัดอุณหภูมิและความชื้นด้วย DHT11
- **Motion/Object Detection:** ตรวจจับการเคลื่อนไหวหรือวัตถุด้วย IR Sensor
- **Flame Detection:** ตรวจจับเปลวไฟด้วย Flame Sensor
- **Light Monitoring:** ตรวจวัดระดับแสงด้วย LDR
- **Relay Control:** ควบคุมไฟผ่าน Relay
- **Buzzer Alert:** แจ้งเตือนด้วย Buzzer และ LED เมื่อระบบตรวจพบเปลวไฟ
- **AUTO Mode:** เมื่อมีการตรวจจับจาก IR และสภาพแวดล้อมมืด ระบบสามารถเปิด Relay อัตโนมัติ
- **MANUAL Mode:** ผู้ใช้สามารถสั่ง Relay และ Buzzer จาก Dashboard
- **Dashboard:** แสดงข้อมูล Sensor และสถานะอุปกรณ์
- **Data Storage:** จัดเก็บข้อมูล Sensor ลง MongoDB

### 3. Starting the System

เปิด Terminal ในโฟลเดอร์โปรเจกต์ `smart-home-iot` แล้วใช้คำสั่ง:

```bash
docker compose build
docker compose up -d
```

ตรวจสอบสถานะ:

```bash
docker compose ps
```

### 4. Accessing Dashboard

Dashboard:
```text
http://localhost:8080
```

FastAPI:
```text
http://localhost:8000
```

Health Check:
```text
http://localhost:8000/api/health
```

### 5. Using Dashboard

**ดู Sensor**
- Temperature
- Humidity
- IR Detection
- Flame Detection
- Light Level

**ควบคุม Actuator**
- Relay: ON / OFF
- Buzzer: ON / OFF

**AUTO / MANUAL**
ระบบรองรับการทำงานแบบ AUTO และ MANUAL ตามที่กำหนดใน ESP32

**ดูข้อมูลย้อนหลัง**
ข้อมูล Sensor ที่ได้รับจะถูกจัดเก็บใน MongoDB collection `sensor_data` และสามารถเรียกข้อมูลผ่าน API ได้

### 6. Stopping the System

```bash
docker compose down
```

---

# Developer Manual

## 7. System Architecture

### IoT Node
ESP32 ทำหน้าที่อ่าน DHT11, IR Sensor, Flame Sensor และ LDR, ประมวลผล AUTO / MANUAL, Publish Sensor Data ผ่าน MQTT, Subscribe Control Command และควบคุม Relay/Buzzer

### MQTT Broker
ใช้ Mosquitto โดยกำหนดค่าใน `mqtt/mosquitto.conf`

### Data Collector
`collector/collector.py` รับข้อมูล MQTT ตรวจสอบข้อมูล และบันทึกลง MongoDB

### MongoDB
Database: `smarthome`  
Collection: `sensor_data`

### FastAPI
`api/main.py` ทำหน้าที่เป็น Web API สำหรับอ่านข้อมูลและส่งคำสั่งควบคุมผ่าน MQTT

### Dashboard
`dashboard/index.html` แสดงข้อมูล Sensor และส่งคำสั่งควบคุม Actuator

## 8. Hardware

### Sensors
- DHT11 — Temperature & Humidity
- IR Obstacle / Proximity Sensor (LM393)
- Flame Sensor
- LDR / Photoresistor Module

### Actuators
- 1-Channel 5V Relay Module — ควบคุมไฟ
- Buzzer + LED Alarm Module — แจ้งเตือน

### Main Controller
- ESP32

## 9. Pin Mapping

| Device | Type | GPIO | Description |
|---|---|---:|---|
| DHT11 | Digital Input | GPIO 4 | Temperature / Humidity |
| IR Sensor | Digital Input | GPIO 27 | Motion / Object Detection |
| Flame Sensor | Digital Input | GPIO 25 | Flame Detection |
| LDR | Analog Input | GPIO 34 | Light Level |
| Relay | Digital Output | GPIO 26 | Relay ON/OFF |
| Buzzer | Digital Output | GPIO 33 | Alarm ON/OFF |

Relay:
```text
GPIO26 HIGH → Relay ON
GPIO26 LOW  → Relay OFF
```

Buzzer:
```text
GPIO33 LOW  → Buzzer ON
GPIO33 HIGH → Buzzer OFF
```

## 10. MQTT Topic

Sensor Data:
```text
smarthome/sensor/data
```

Control Command:
```text
smarthome/command
```

## 11. MQTT Payload

### Sensor Data

```json
{
  "device_id": "ESP32_01",
  "temperature": 31.5,
  "humidity": 68.2,
  "ir_detected": false,
  "flame": false,
  "light": 3500
}
```

| Field | Type | Description |
|---|---|---|
| `device_id` | String | รหัสอุปกรณ์ |
| `temperature` | Number | อุณหภูมิ |
| `humidity` | Number | ความชื้น |
| `ir_detected` | Boolean | สถานะ IR |
| `flame` | Boolean | สถานะ Flame |
| `light` | Number | ค่าความสว่าง |

### Control Command

```json
{
  "device_id": "ESP32_01",
  "actuator": "relay",
  "command": "ON"
}
```

ตัวอย่างคำสั่ง Buzzer:

```json
{
  "device_id": "ESP32_01",
  "actuator": "buzzer",
  "command": "ON"
}
```

## 12. Database

ระบบใช้ MongoDB:

```text
Database: smarthome
Collection: sensor_data
```

ตัวอย่าง Document:

```json
{
  "_id": "ObjectId(...)",
  "device_id": "ESP32_01",
  "temperature": 31.5,
  "humidity": 68.2,
  "ir_detected": false,
  "flame": false,
  "light": 3500,
  "received_at": "2026-09-27T15:00:00Z"
}
```

| Field | Type | Description |
|---|---|---|
| `_id` | ObjectId | รหัสเอกสาร MongoDB |
| `device_id` | String | รหัส ESP32 |
| `temperature` | Number | อุณหภูมิ |
| `humidity` | Number | ความชื้น |
| `ir_detected` | Boolean | สถานะ IR |
| `flame` | Boolean | สถานะ Flame |
| `light` | Number | ค่าจาก LDR |
| `received_at` | Date | เวลาที่ Collector ได้รับข้อมูล |

## 13. API Endpoint

| Method | Endpoint | Description |
|---|---|---|
| GET | `/` | ตรวจสอบ API |
| GET | `/api/health` | ตรวจสอบ API และ Database |
| GET | `/api/sensors/latest` | ข้อมูล Sensor ล่าสุด |
| GET | `/api/sensors` | ข้อมูล Sensor |
| POST | `/api/command` | ส่งคำสั่ง Relay / Buzzer |

ตัวอย่าง:
```json
{
  "device_id": "ESP32_01",
  "actuator": "relay",
  "command": "ON"
}
```

## 14. Docker Services

| Service | Container | หน้าที่ | Port |
|---|---|---|---:|
| MQTT | `smarthome-mqtt` | MQTT Broker | 1883 |
| MongoDB | `smarthome-mongodb` | Database | 27017 |
| Collector | `smarthome-collector` | รับ MQTT และบันทึก DB | - |
| API | `smarthome-api` | FastAPI | 8000 |
| Dashboard | `smarthome-dashboard` | Web Dashboard | 8080 |

Service names:
```text
mqtt
mongodb
collector
api
dashboard
```

## 15. Environment Variables

### Collector
```env
MQTT_BROKER=mqtt
MQTT_PORT=1883
MONGO_URI=mongodb://mongodb:27017
MONGO_DB=smarthome
MONGO_COLLECTION=sensor_data
```

### API
```env
MONGO_URI=mongodb://mongodb:27017
MONGO_DB=smarthome
MONGO_COLLECTION=sensor_data
MQTT_BROKER=mqtt
MQTT_PORT=1883
```

## 16. Project Structure

```text
smart-home-iot/
├── docker-compose.yml
├── mqtt/
│   └── mosquitto.conf
├── collector/
│   ├── collector.py
│   ├── Dockerfile
│   └── requirements.txt
├── api/
│   ├── main.py
│   ├── Dockerfile
│   └── requirements.txt
├── dashboard/
│   ├── index.html
│   └── Dockerfile
└── esp32/
    └── smart_home_iot/
        └── smart_home_iot.ino
```

## 17. Build

```bash
docker compose build
```

## 18. Run

```bash
docker compose up -d
docker compose ps
```

## 19. Logs

```bash
docker compose logs -f
```

Collector:
```bash
docker compose logs -f collector
```

API:
```bash
docker compose logs -f api
```

MQTT:
```bash
docker compose logs -f mqtt
```

## 20. Troubleshooting

### ESP32 ไม่เชื่อมต่อ Wi-Fi
ตรวจสอบ SSID, Password, Server IP และสัญญาณ Wi-Fi

### ESP32 ไม่เชื่อมต่อ MQTT
ตรวจสอบ MQTT Broker, Port `1883`, Server IP และ `mqtt/mosquitto.conf`

### MQTT Message ไม่เข้า Collector
ตรวจสอบ Topic `smarthome/sensor/data` และ:
```bash
docker compose logs -f collector
```

### MongoDB ไม่มีข้อมูล
ตรวจสอบ:
```bash
docker compose ps
docker compose logs -f collector
```

### Dashboard เปิดไม่ได้
ตรวจสอบ:
```bash
docker compose ps
docker compose logs -f dashboard
```
แล้วเปิด `http://localhost:8080`

### Dashboard ส่งคำสั่งไม่ได้
ตรวจสอบ FastAPI, `/api/command`, MQTT Broker, Topic `smarthome/command` และการเชื่อมต่อ MQTT ของ ESP32

### Relay ไม่ตอบสนอง
ตรวจสอบ GPIO26:
```text
HIGH = ON
LOW  = OFF
```

### Buzzer ไม่ตอบสนอง
ตรวจสอบ GPIO33:
```text
LOW  = ON
HIGH = OFF
```

## 21. End-to-End Data Flow

### Sensor Data Flow
```text
Sensor
   ↓
ESP32
   ↓
Wi-Fi
   ↓
MQTT Broker
   ↓
Collector
   ↓
MongoDB
   ↓
FastAPI
   ↓
Dashboard
```

### Control Flow
```text
Dashboard
   ↓
FastAPI
   ↓
MQTT Broker
   ↓
ESP32
   ↓
Relay / Buzzer
```

ระบบรองรับทั้งการส่งข้อมูลจาก Sensor ไปยัง Dashboard และการส่งคำสั่งจาก Dashboard กลับไปควบคุม Actuator