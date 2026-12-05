# Cabinet Guard
## Keshav Mehta, Vivek Srirama, and Richard Zou

## About

Home routers, modems, and switches often sit in a closed TV cabinet or closet with no airflow. Most consumer routers are rated for about 40 °C ambient; when they overheat they slow down, drop Wi-Fi or fail early, and nobody notices until the internet stops working.
CabinetGuard is a small ESP32 device that lives in the cabinet, measures the air temperature, and warns the owner locally and remotely. Our goals were a local alarm that works with no network, remote readings with history, and unattended operation for days.
Every 10 s the device reads a BMP280 sensor, applies a calibration offset kept in flash, and compares the result with a limit the user picks with a potentiometer and confirms with a button. Above the limit a red LED and buzzer go on; otherwise a green LED shows. An OLED shows the temperature and limit. Readings and a 60-second heartbeat travel over Wi-Fi as MQTT over TLS to an EMQX Cloud broker, which marks the device offline through a last-will message if it disappears. Node-RED subscribes to all device topics and writes readings into InfluxDB, and Grafana graphs them; these three run in Docker.

## Results

Readings flow end to end from sensor to dashboard, and the firmware reconnects on its own after Wi-Fi, broker or sensor dropouts. Message signing, flash buffering, NTP timestamps the vent servo and phone alerts were planned but not finished.

## Docker services/Setup

The Docker Compose stack reads InfluxDB initialization settings from a local
`.env` file, which is not tracked by Git. From `src/cabinetguard-stack`, copy
`.env.example` to `.env` and replace the example password and token with
unique values. Then start the services:

```sh
cd src/cabinetguard-stack
cp .env.example .env
# Edit .env with your own settings before starting the services.
docker compose up -d
```

Compose substitutes these values into the InfluxDB container environment.
Keep `.env` private and do not commit it. The example file contains placeholders
only; it is safe to commit.