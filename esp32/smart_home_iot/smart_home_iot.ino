#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// =====================================================
// WiFi
// =====================================================
const char* WIFI_SSID = "Your WiFi SSID";
const char* WIFI_PASSWORD = "Your WiFi Password";

// =====================================================
// MQTT
// =====================================================
const char* MQTT_SERVER = "Your MQTT Broker IP or Hostname";
const int MQTT_PORT = 1883;

const char* SENSOR_TOPIC  = "smarthome/sensor/data";
const char* COMMAND_TOPIC = "smarthome/command";

const char* DEVICE_ID = "ESP32_01";

// =====================================================
// SENSOR PINS
// =====================================================
#define DHT_PIN       4
#define IR_PIN        27
#define FLAME_PIN     25
#define LDR_PIN       34

#define DHT_TYPE DHT11

// =====================================================
// ACTUATOR PINS
// =====================================================
#define RELAY_PIN     26
#define BUZZER_PIN    33

// =====================================================
// DHT
// =====================================================
DHT dht(DHT_PIN, DHT_TYPE);

// =====================================================
// WiFi / MQTT
// =====================================================
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// =====================================================
// CONTROL MODE
// =====================================================
enum ControlMode {
  AUTO_MODE,
  MANUAL_MODE
};

ControlMode relayMode = AUTO_MODE;
ControlMode buzzerMode = AUTO_MODE;

// =====================================================
// ACTUATOR STATE
// =====================================================
bool relayState = false;
bool buzzerState = false;

// =====================================================
// LDR THRESHOLD
// =====================================================
// จากค่าที่ทดสอบ:
// ค่ามาก = มืด
// ค่าน้อย = สว่าง
const int LIGHT_ON_THRESHOLD  = 3800;
const int LIGHT_OFF_THRESHOLD = 3200;


// =====================================================
// RELAY CONTROL
// =====================================================
// ใช้ Active-HIGH
// HIGH = Relay ON
// LOW  = Relay OFF
// =====================================================
void setRelay(bool state, const char* reason) {

  relayState = state;

  if (state) {
    digitalWrite(RELAY_PIN, HIGH);
  } else {
    digitalWrite(RELAY_PIN, LOW);
  }

  Serial.print("RELAY: ");
  Serial.print(state ? "ON" : "OFF");
  Serial.print(" | ");
  Serial.println(reason);
}


// =====================================================
// BUZZER CONTROL
// =====================================================
// Buzzer Active-LOW
// LOW  = ON
// HIGH = OFF
// =====================================================
void setBuzzer(bool state, const char* reason) {

  buzzerState = state;

  if (state) {
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    digitalWrite(BUZZER_PIN, HIGH);
  }

  Serial.print("BUZZER: ");
  Serial.print(state ? "ON" : "OFF");
  Serial.print(" | ");
  Serial.println(reason);
}


// =====================================================
// WIFI
// =====================================================
void setupWiFi() {

  Serial.println();
  Serial.println("=================================");
  Serial.println("Connecting to WiFi...");
  Serial.print("SSID: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");

  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("RSSI: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  Serial.println("=================================");
}


// =====================================================
// MQTT CALLBACK
// =====================================================
void mqttCallback(
  char* topic,
  byte* payload,
  unsigned int length
) {

  Serial.println();
  Serial.println("========== MQTT COMMAND ==========");

  Serial.print("Topic: ");
  Serial.println(topic);


  // ---------------------------------------------------
  // Convert payload to String
  // ---------------------------------------------------

  String message = "";

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }


  // ---------------------------------------------------
  // Remove whitespace
  // ---------------------------------------------------

  message.replace(" ", "");
  message.replace("\n", "");
  message.replace("\r", "");
  message.replace("\t", "");


  Serial.print("Payload: ");
  Serial.println(message);


  // ===================================================
  // CHECK DEVICE ID
  // ===================================================

  if (
    message.indexOf(
      "\"device_id\":\"ESP32_01\""
    ) < 0
  ) {

    Serial.println("Invalid device_id");
    Serial.println("==================================");

    return;
  }


  // ===================================================
  // RELAY COMMAND
  // ===================================================

  if (
    message.indexOf(
      "\"actuator\":\"relay\""
    ) >= 0
  ) {


    // -------------------------------------------------
    // AUTO
    // -------------------------------------------------

    if (
      message.indexOf(
        "\"command\":\"AUTO\""
      ) >= 0
    ) {

      relayMode = AUTO_MODE;

      Serial.println("RELAY MODE -> AUTO");

      Serial.println(
        "Relay controlled by IR + LDR"
      );
    }


    // -------------------------------------------------
    // ON
    // -------------------------------------------------

    else if (
      message.indexOf(
        "\"command\":\"ON\""
      ) >= 0
    ) {

      relayMode = MANUAL_MODE;

      setRelay(
        true,
        "MANUAL MQTT"
      );

      Serial.println(
        "RELAY MODE -> MANUAL"
      );
    }


    // -------------------------------------------------
    // OFF
    // -------------------------------------------------

    else if (
      message.indexOf(
        "\"command\":\"OFF\""
      ) >= 0
    ) {

      relayMode = MANUAL_MODE;

      setRelay(
        false,
        "MANUAL MQTT"
      );

      Serial.println(
        "RELAY MODE -> MANUAL"
      );
    }
  }


  // ===================================================
  // BUZZER COMMAND
  // ===================================================

  if (
    message.indexOf(
      "\"actuator\":\"buzzer\""
    ) >= 0
  ) {


    // -------------------------------------------------
    // AUTO
    // -------------------------------------------------

    if (
      message.indexOf(
        "\"command\":\"AUTO\""
      ) >= 0
    ) {

      buzzerMode = AUTO_MODE;

      Serial.println(
        "BUZZER MODE -> AUTO"
      );
    }


    // -------------------------------------------------
    // ON
    // -------------------------------------------------

    else if (
      message.indexOf(
        "\"command\":\"ON\""
      ) >= 0
    ) {

      buzzerMode = MANUAL_MODE;

      setBuzzer(
        true,
        "MANUAL MQTT"
      );

      Serial.println(
        "BUZZER MODE -> MANUAL"
      );
    }


    // -------------------------------------------------
    // OFF
    // -------------------------------------------------

    else if (
      message.indexOf(
        "\"command\":\"OFF\""
      ) >= 0
    ) {

      buzzerMode = MANUAL_MODE;

      setBuzzer(
        false,
        "MANUAL MQTT"
      );

      Serial.println(
        "BUZZER MODE -> MANUAL"
      );
    }
  }


  Serial.println(
    "=================================="
  );
}


// =====================================================
// MQTT CONNECT
// =====================================================
void reconnectMQTT() {

  while (!mqttClient.connected()) {

    Serial.println();
    Serial.println("Connecting to MQTT...");


    String clientId = "ESP32_01_";

    clientId += String(
      random(0xffff),
      HEX
    );


    if (
      mqttClient.connect(
        clientId.c_str()
      )
    ) {

      Serial.println(
        "MQTT connected!"
      );


      // Subscribe command topic

      mqttClient.subscribe(
        COMMAND_TOPIC
      );


      Serial.print(
        "Subscribed to: "
      );

      Serial.println(
        COMMAND_TOPIC
      );

    }

    else {

      Serial.print(
        "MQTT failed, state="
      );

      Serial.println(
        mqttClient.state()
      );

      Serial.println(
        "Retrying in 2 seconds..."
      );

      delay(2000);
    }
  }
}


// =====================================================
// AUTOMATIC CONTROL
// =====================================================
void automaticControl(
  bool irDetected,
  bool flameDetected,
  int lightValue
) {


  // ===================================================
  // RELAY + LED
  // ===================================================

  if (
    relayMode == AUTO_MODE
  ) {


    // -----------------------------------------------
    // DARK
    // -----------------------------------------------

    bool dark =
      lightValue >= LIGHT_ON_THRESHOLD;


    // -----------------------------------------------
    // BRIGHT
    // -----------------------------------------------

    bool bright =
      lightValue <= LIGHT_OFF_THRESHOLD;


    // -----------------------------------------------
    // PERSON + DARK
    // -----------------------------------------------

    if (
      irDetected &&
      dark
    ) {

      if (!relayState) {

        setRelay(
          true,
          "AUTO: PERSON + DARK"
        );
      }
    }


    // -----------------------------------------------
    // NO PERSON OR BRIGHT
    // -----------------------------------------------

    else if (
      !irDetected ||
      bright
    ) {

      if (relayState) {

        setRelay(
          false,
          "AUTO: NO PERSON OR BRIGHT"
        );
      }
    }
  }


  // ===================================================
  // BUZZER + FLAME SENSOR
  // ===================================================

  if (
    buzzerMode == AUTO_MODE
  ) {


    if (flameDetected) {

      if (!buzzerState) {

        setBuzzer(
          true,
          "AUTO: FLAME DETECTED"
        );
      }

    }

    else {

      if (buzzerState) {

        setBuzzer(
          false,
          "AUTO: SAFE"
        );
      }
    }
  }
}


// =====================================================
// READ SENSORS + MQTT PUBLISH
// =====================================================
void readAndPublishSensors() {


  // ===================================================
  // DHT11
  // ===================================================

  float temperature =
    dht.readTemperature();

  float humidity =
    dht.readHumidity();


  // ===================================================
  // IR
  // ===================================================

  int irRaw =
    digitalRead(IR_PIN);


  // IR module:
// LOW = detected
  bool irDetected =
    (irRaw == LOW);


  // ===================================================
  // FLAME
  // ===================================================

  int flameRaw =
    digitalRead(FLAME_PIN);


  // Flame sensor:
// LOW = flame detected
  bool flameDetected =
    (flameRaw == LOW);


  // ===================================================
  // LDR
  // ===================================================

  int lightValue =
    analogRead(LDR_PIN);


  // ===================================================
  // AUTOMATIC CONTROL
  // ===================================================

  automaticControl(
    irDetected,
    flameDetected,
    lightValue
  );


  // ===================================================
  // DHT ERROR
  // ===================================================

  if (
    isnan(temperature) ||
    isnan(humidity)
  ) {

    Serial.println(
      "DHT11 read failed!"
    );

    return;
  }


  // ===================================================
  // SERIAL MONITOR
  // ===================================================

  Serial.println();
  Serial.println(
    "========== SENSOR DATA =========="
  );


  Serial.print(
    "Temperature : "
  );

  Serial.print(
    temperature
  );

  Serial.println(
    " °C"
  );


  Serial.print(
    "Humidity    : "
  );

  Serial.print(
    humidity
  );

  Serial.println(
    " %"
  );


  Serial.print(
    "IR          : "
  );

  if (irDetected) {
    Serial.println(
      "DETECTED"
    );
  } else {
    Serial.println(
      "CLEAR"
    );
  }


  Serial.print(
    "Flame       : "
  );

  if (flameDetected) {
    Serial.println(
      "DETECTED"
    );
  } else {
    Serial.println(
      "SAFE"
    );
  }


  Serial.print(
    "LDR         : "
  );

  Serial.println(
    lightValue
  );


  Serial.print(
    "Relay       : "
  );

  Serial.println(
    relayState ?
    "ON" :
    "OFF"
  );


  Serial.print(
    "Relay Mode  : "
  );

  Serial.println(
    relayMode == AUTO_MODE ?
    "AUTO" :
    "MANUAL"
  );


  Serial.print(
    "Buzzer      : "
  );

  Serial.println(
    buzzerState ?
    "ON" :
    "OFF"
  );


  Serial.print(
    "Buzzer Mode : "
  );

  Serial.println(
    buzzerMode == AUTO_MODE ?
    "AUTO" :
    "MANUAL"
  );


  Serial.println(
    "================================="
  );


  // ===================================================
  // MQTT JSON
  // ===================================================

  String payload = "{";


  payload +=
    "\"device_id\":\"";

  payload +=
    DEVICE_ID;

  payload +=
    "\",";


  payload +=
    "\"temperature\":";

  payload +=
    String(
      temperature,
      1
    );

  payload +=
    ",";


  payload +=
    "\"humidity\":";

  payload +=
    String(
      humidity,
      1
    );

  payload +=
    ",";


  payload +=
    "\"ir_detected\":";

  payload +=
    irDetected ?
    "true" :
    "false";

  payload +=
    ",";


  payload +=
    "\"flame\":";

  payload +=
    flameDetected ?
    "true" :
    "false";

  payload +=
    ",";


  payload +=
    "\"light\":";

  payload +=
    String(
      lightValue
    );


  payload +=
    "}";


  // ===================================================
  // MQTT PUBLISH
  // ===================================================

  if (
    mqttClient.connected()
  ) {

    mqttClient.publish(
      SENSOR_TOPIC,
      payload.c_str()
    );


    Serial.print(
      "MQTT Published: "
    );

    Serial.println(
      payload
    );
  }
}


// =====================================================
// SETUP
// =====================================================
void setup() {

  Serial.begin(
    115200
  );

  delay(1000);


  Serial.println();
  Serial.println(
    "================================="
  );

  Serial.println(
    "       SMART HOME IoT SYSTEM"
  );

  Serial.println(
    "================================="
  );


  // ===================================================
  // SENSOR SETUP
  // ===================================================

  pinMode(
    IR_PIN,
    INPUT
  );

  pinMode(
    FLAME_PIN,
    INPUT
  );

  pinMode(
    LDR_PIN,
    INPUT
  );


  dht.begin();


  // ===================================================
  // RELAY SETUP
  // ===================================================

  pinMode(
    RELAY_PIN,
    OUTPUT
  );


  // Relay OFF at startup
  // Active-HIGH
  digitalWrite(
    RELAY_PIN,
    LOW
  );


  relayState = false;


  // ===================================================
  // BUZZER SETUP
  // ===================================================

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );


  // Buzzer OFF
  // Active-LOW
  digitalWrite(
    BUZZER_PIN,
    HIGH
  );


  buzzerState = false;


  // ===================================================
  // WIFI
  // ===================================================

  setupWiFi();


  // ===================================================
  // MQTT
  // ===================================================

  mqttClient.setServer(
    MQTT_SERVER,
    MQTT_PORT
  );


  mqttClient.setCallback(
    mqttCallback
  );


  Serial.println();
  Serial.println(
    "System Ready!"
  );

  Serial.println(
    "Relay = GPIO26"
  );

  Serial.println(
    "LED is connected through Relay"
  );

  Serial.println(
    "GPIO32 is NOT USED"
  );

  Serial.println(
    "Relay Logic = ACTIVE HIGH"
  );
}


// =====================================================
// LOOP
// =====================================================
void loop() {


  // ===================================================
  // MQTT
  // ===================================================

  if (
    !mqttClient.connected()
  ) {

    reconnectMQTT();
  }


  mqttClient.loop();


  // ===================================================
  // SENSOR READ EVERY 2 SECONDS
  // ===================================================

  static unsigned long lastRead = 0;


  if (
    millis() - lastRead >= 2000
  ) {

    lastRead =
      millis();


    readAndPublishSensors();
  }
}