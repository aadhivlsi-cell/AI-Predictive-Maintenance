/*
 * AI-Enabled Predictive Maintenance Device for Transportation Systems
 * Target MCU: ESP32 DevKit V1
 * Sensors: MPU6050 (I2C Vibration/IMU), DS18B20 (OneWire Temperature)
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <arduinoFFT.h>
#include <ArduinoJson.h>
#include "model_config.h"

// -------- Network & MQTT Configuration --------
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "transport/pdm/telemetry";
const char* DEVICE_ID     = "TRN-PDM-001";

// -------- Hardware Pins --------
#define ONE_WIRE_BUS 4
#define LED_NORMAL   25
#define LED_WARNING  26
#define LED_CRITICAL 27
#define BUZZER_PIN   14

// -------- Sampling & FFT Parameters --------
#define SAMPLES 128
#define SAMPLING_FREQUENCY 200.0 // Hz

double vReal[SAMPLES];
double vImag[SAMPLES];
ArduinoFFT<double> FFT = ArduinoFFT<double>(vReal, vImag, SAMPLES, SAMPLING_FREQUENCY);

Adafruit_MPU6050 mpu;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);

WiFiClient espClient;
PubSubClient mqttClient(espClient);

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("
WiFi Connected. IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("
WiFi Failed. Running in offline edge mode.");
  }
}

void reconnectMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!mqttClient.connected()) {
    String clientId = String(DEVICE_ID) + "-" + String(random(0xffff), HEX);
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("MQTT connected.");
    }
  }
}

float computeAnomalyScore(float rms, float kurtosis, float tempC, float crestFactor) {
  float nRms  = rms / 2.5f;
  float nKurt = kurtosis / 8.0f;
  float nTemp = tempC / 100.0f;
  float nCrst = crestFactor / 6.0f;
  float z = (W_RMS * nRms) + (W_KURTOSIS * nKurt) + (W_TEMP * nTemp) + (W_CREST * nCrst) + BIAS;
  return 1.0f / (1.0f + exp(-z)); // Sigmoid probability
}

void updateIndicators(const char* status) {
  digitalWrite(LED_NORMAL,   strcmp(status, "NORMAL") == 0);
  digitalWrite(LED_WARNING,  strcmp(status, "WARNING") == 0);
  digitalWrite(LED_CRITICAL, strcmp(status, "CRITICAL") == 0);
  digitalWrite(BUZZER_PIN,   strcmp(status, "CRITICAL") == 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_NORMAL, OUTPUT);
  pinMode(LED_WARNING, OUTPUT);
  pinMode(LED_CRITICAL, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.begin(21, 22);
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 sensor!");
    while (1) { delay(500); }
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

  tempSensor.begin();
  connectWiFi();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  unsigned long samplingPeriodUs = round(1000000.0 / SAMPLING_FREQUENCY);
  double sumSq = 0.0;
  double sumMean = 0.0;
  double peakAbs = 0.0;
  double rawSamples[SAMPLES];

  // Acquire vibration magnitude samples
  for (int i = 0; i < SAMPLES; i++) {
    unsigned long startMicros = micros();
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    double ax = a.acceleration.x / 9.80665;
    double ay = a.acceleration.y / 9.80665;
    double az = (a.acceleration.z / 9.80665) - 1.0; // remove static 1g bias
    double mag = sqrt(ax * ax + ay * ay + az * az);

    rawSamples[i] = mag;
    vReal[i] = mag;
    vImag[i] = 0.0;
    sumMean += mag;
    sumSq += mag * mag;
    if (fabs(mag) > peakAbs) peakAbs = fabs(mag);

    while (micros() - startMicros < samplingPeriodUs) {
      // wait for next sample tick
    }
  }

  float mean = sumMean / SAMPLES;
  float rms = sqrt(sumSq / SAMPLES);
  float crestFactor = (rms > 0.001f) ? (peakAbs / rms) : 0.0f;

  // Kurtosis
  double m4 = 0.0, m2 = 0.0;
  for (int i = 0; i < SAMPLES; i++) {
    double diff = rawSamples[i] - mean;
    m2 += diff * diff;
    m4 += diff * diff * diff * diff;
  }
  m2 /= SAMPLES;
  m4 /= SAMPLES;
  float kurtosis = (m2 > 1e-6) ? (m4 / (m2 * m2)) : 0.0f;

  // FFT Dominant Frequency
  FFT.windowing(FFTWindow::Hamming, FFTDirection::Forward);
  FFT.compute(FFTDirection::Forward);
  FFT.complexToMagnitude();
  float peakFreq = FFT.majorPeak();

  // Temperature Reading
  tempSensor.requestTemperatures();
  float tempC = tempSensor.getTempCByIndex(0);
  if (tempC == DEVICE_DISCONNECTED_C) tempC = 0.0f;

  // Edge AI Inference & Status Classification
  float anomalyScore = computeAnomalyScore(rms, kurtosis, tempC, crestFactor);
  const char* status = "NORMAL";
  if (rms >= RMS_CRIT_THRESHOLD || tempC >= TEMP_CRIT_THRESHOLD || anomalyScore >= 0.78f) {
    status = "CRITICAL";
  } else if (rms >= RMS_WARN_THRESHOLD || tempC >= TEMP_WARN_THRESHOLD || kurtosis >= KURTOSIS_WARN_THRESHOLD || anomalyScore >= 0.45f) {
    status = "WARNING";
  }
  updateIndicators(status);

  // Build JSON Payload
  StaticJsonDocument<256> doc;
  doc["device_id"] = DEVICE_ID;
  doc["rms_g"] = serialized(String(rms, 3));
  doc["peak_g"] = serialized(String(peakAbs, 3));
  doc["crest_factor"] = serialized(String(crestFactor, 2));
  doc["kurtosis"] = serialized(String(kurtosis, 2));
  doc["peak_freq_hz"] = serialized(String(peakFreq, 1));
  doc["temp_c"] = serialized(String(tempC, 2));
  doc["anomaly_score"] = serialized(String(anomalyScore, 3));
  doc["status"] = status;

  char payload[256];
  serializeJson(doc, payload);
  Serial.println(payload);

  if (mqttClient.connected()) {
    mqttClient.publish(MQTT_TOPIC, payload);
  }

  delay(2000);
}
