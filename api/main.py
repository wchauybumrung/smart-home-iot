from fastapi import FastAPI, Query, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from pymongo import MongoClient
import paho.mqtt.publish as mqtt_publish
import os


# ========================================
# FastAPI
# ========================================

app = FastAPI(
    title="Smart Home IoT API",
    description="REST API for Smart Home IoT System",
    version="1.0.0"
)


# ========================================
# CORS
# ========================================

app.add_middleware(
    CORSMiddleware,
    allow_origins=["http://localhost:8080"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)


# ========================================
# MongoDB
# ========================================

MONGO_URI = os.getenv(
    "MONGO_URI",
    "mongodb://mongodb:27017"
)

MONGO_DB = os.getenv(
    "MONGO_DB",
    "smarthome"
)

MONGO_COLLECTION = os.getenv(
    "MONGO_COLLECTION",
    "sensor_data"
)


client = MongoClient(MONGO_URI)

db = client[MONGO_DB]

collection = db[MONGO_COLLECTION]


# ========================================
# MQTT
# ========================================

MQTT_BROKER = os.getenv(
    "MQTT_BROKER",
    "mqtt"
)

MQTT_PORT = int(
    os.getenv(
        "MQTT_PORT",
        "1883"
    )
)

COMMAND_TOPIC = "smarthome/command"


# ========================================
# Root
# ========================================

@app.get("/")
def root():

    return {
        "message": "Smart Home IoT API",
        "status": "running"
    }


# ========================================
# Health
# ========================================

@app.get("/api/health")
def health():

    try:

        client.admin.command("ping")

        return {
            "status": "ok",
            "database": "connected"
        }

    except Exception as e:

        return {
            "status": "error",
            "database": "disconnected",
            "message": str(e)
        }


# ========================================
# Latest Sensor
# ========================================

@app.get("/api/sensors/latest")
def get_latest_sensor():

    data = collection.find_one(
        {
            "ir_detected": {
                "$exists": True
            }
        },
        sort=[
            ("received_at", -1)
        ]
    )

    if not data:

        return {
            "message": "No sensor data found"
        }

    return {

        "device_id":
            data.get("device_id"),

        "temperature":
            data.get("temperature"),

        "humidity":
            data.get("humidity"),

        "ir_detected":
            data.get("ir_detected"),

        "flame":
            data.get("flame"),

        "light":
            data.get("light"),

        "received_at":
            data.get("received_at")
    }


# ========================================
# Sensor History
# ========================================

@app.get("/api/sensors")
def get_sensors(
    limit: int = Query(
        default=10,
        ge=1,
        le=100
    )
):

    documents = list(
        collection.find(
            {
                "ir_detected": {
                    "$exists": True
                }
            },
            sort=[
                ("received_at", -1)
            ]
        ).limit(limit)
    )

    data = []

    for item in documents:

        data.append({

            "device_id":
                item.get("device_id"),

            "temperature":
                item.get("temperature"),

            "humidity":
                item.get("humidity"),

            "ir_detected":
                item.get("ir_detected"),

            "flame":
                item.get("flame"),

            "light":
                item.get("light"),

            "received_at":
                item.get("received_at")
        })

    return {
        "count": len(data),
        "data": data
    }


# ========================================
# Actuator Command
# ========================================

@app.post("/api/command")
def send_command(command: dict):

    device_id = command.get(
        "device_id"
    )

    actuator = command.get(
        "actuator"
    )

    action = command.get(
        "command"
    )


    # ====================================
    # Validation
    # ====================================

    if device_id != "ESP32_01":

        raise HTTPException(
            status_code=400,
            detail="Invalid device_id"
        )


    if actuator not in [
        "relay",
        "buzzer"
    ]:

        raise HTTPException(
            status_code=400,
            detail="Invalid actuator"
        )


    if action not in [
        "ON",
        "OFF"
    ]:

        raise HTTPException(
            status_code=400,
            detail="Invalid command"
        )


    # ====================================
    # MQTT Payload
    # ====================================

    payload = {
        "device_id": device_id,
        "actuator": actuator,
        "command": action
    }


    try:

        mqtt_publish.single(
            COMMAND_TOPIC,
            payload=str(payload).replace("'", '"'),
            hostname=MQTT_BROKER,
            port=MQTT_PORT
        )

        return {

            "status": "success",

            "message":
                "Command sent successfully",

            "topic":
                COMMAND_TOPIC,

            "payload":
                payload
        }


    except Exception as e:

        raise HTTPException(
            status_code=500,
            detail=f"MQTT publish failed: {str(e)}"
        )