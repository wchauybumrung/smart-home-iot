import json
import logging
import os
from datetime import datetime, timezone

import paho.mqtt.client as mqtt
from pymongo import MongoClient


# =============================
# MQTT Configuration
# =============================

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

MQTT_TOPIC = "smarthome/sensor/data"


# =============================
# MongoDB Configuration
# =============================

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


# =============================
# Logging
# =============================

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s [%(levelname)s] %(message)s"
)

logger = logging.getLogger(__name__)


# =============================
# MongoDB
# =============================

mongo_client = MongoClient(MONGO_URI)

db = mongo_client[MONGO_DB]

collection = db[MONGO_COLLECTION]


# =============================
# Validate Sensor Data
# =============================

def validate_data(data):

    required_fields = [
        "device_id",
        "temperature",
        "humidity",
        "ir_detected",
        "flame",
        "light"
    ]

    # Check required fields

    for field in required_fields:

        if field not in data:

            return False, f"Missing field: {field}"


    # Check data types

    if not isinstance(
        data["device_id"],
        str
    ):

        return False, "device_id must be string"


    if not isinstance(
        data["temperature"],
        (int, float)
    ):

        return False, "temperature must be number"


    if not isinstance(
        data["humidity"],
        (int, float)
    ):

        return False, "humidity must be number"


    if not isinstance(
        data["ir_detected"],
        bool
    ):

        return False, "ir_detected must be boolean"


    if not isinstance(
        data["flame"],
        bool
    ):

        return False, "flame must be boolean"


    if not isinstance(
        data["light"],
        (int, float)
    ):

        return False, "light must be number"


    return True, "Valid"


# =============================
# MQTT Connected
# =============================

def on_connect(
    client,
    userdata,
    flags,
    reason_code,
    properties=None
):

    if reason_code == 0:

        logger.info(
            "Connected to MQTT broker"
        )

        client.subscribe(
            MQTT_TOPIC
        )

        logger.info(
            f"Subscribed to: {MQTT_TOPIC}"
        )

    else:

        logger.error(
            f"MQTT connection failed: {reason_code}"
        )


# =============================
# MQTT Message
# =============================

def on_message(
    client,
    userdata,
    msg
):

    logger.info(
        f"Received message from {msg.topic}"
    )

    try:

        # Decode payload

        payload = msg.payload.decode(
            "utf-8"
        )

        logger.info(
            f"Payload: {payload}"
        )


        # Convert JSON

        data = json.loads(
            payload
        )


        # Validate

        valid, message = validate_data(
            data
        )


        if not valid:

            logger.error(
                f"Validation failed: {message}"
            )

            return


        # MongoDB document

        document = {

            "device_id":
                data["device_id"],

            "temperature":
                data["temperature"],

            "humidity":
                data["humidity"],

            "ir_detected":
                data["ir_detected"],

            "flame":
                data["flame"],

            "light":
                data["light"],

            "received_at":
                datetime.now(
                    timezone.utc
                )
        }


        # Insert MongoDB

        result = collection.insert_one(
            document
        )


        logger.info(
            "MongoDB insert success: "
            f"{result.inserted_id}"
        )


    except json.JSONDecodeError:

        logger.error(
            "Invalid JSON received"
        )


    except Exception as e:

        logger.error(
            f"Error processing message: {e}"
        )


# =============================
# MQTT Client
# =============================

client = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2
)

client.on_connect = on_connect

client.on_message = on_message


# =============================
# Start Collector
# =============================

logger.info(
    f"Connecting to MQTT broker "
    f"{MQTT_BROKER}:{MQTT_PORT}"
)


client.connect(
    MQTT_BROKER,
    MQTT_PORT,
    60
)


client.loop_forever()