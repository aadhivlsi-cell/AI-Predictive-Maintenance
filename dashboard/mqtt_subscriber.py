import json
import paho.mqtt.client as mqtt

BROKER = "broker.hivemq.com"
PORT = 1883
TOPIC = "transport/pdm/telemetry"

def on_connect(client, userdata, flags, rc):
    print(f"Connected to MQTT broker (rc={rc}). Subscribing to {TOPIC}...")
    client.subscribe(TOPIC)

def on_message(client, userdata, msg):
    try:
        data = json.loads(msg.payload.decode("utf-8"))
        print(
            f"[{data.get('device_id')}] Status={data.get('status')} | "
            f"RMS={data.get('rms_g')}g | Kurt={data.get('kurtosis')} | "
            f"Temp={data.get('temp_c')}C | Score={data.get('anomaly_score')}"
        )
    except Exception as e:
        print(f"Error parsing message: {e}")

if __name__ == "__main__":
    client = mqtt.Client()
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(BROKER, PORT, 60)
    client.loop_forever()
