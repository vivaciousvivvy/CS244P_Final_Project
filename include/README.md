# CabinetGuard

## Setting up `secrets.h`

Passwords never go on GitHub. Each person keeps their own `secrets.h`, made from the template.

1. Copy the template:
   ```
   cp include/example.secrets.h include/secrets.h
   ```

2. Open `include/secrets.h` and fill in:

   | Setting | Where to find it |
   |---|---|
   | `WIFI_SSID`, `WIFI_PASSWORD` | Your Wi-Fi. 2.4 GHz only, no campus login networks (eduroam). A phone hotspot works. |
   | `MQTT_HOST` | EMQX Cloud console, your deployment, **Overview** page |
   | `MQTT_PORT` | `8883` |
   | `MQTT_USERNAME`, `MQTT_PASSWORD` | EMQX Cloud console, **Access Control**, **Authentication** (the device account, not your EMQX login) |
   | `MQTT_CA_CERT` | Download from the deployment's **Overview** page. Open the `.crt` file in a text editor and paste the whole thing, including the BEGIN and END lines. |

3. Make sure `include/secrets.h` is listed in `.gitignore`, so it is never committed.

## Cabinet temperature limit controls

On startup, use the potentiometer on GPIO 34 to choose a cabinet temperature
limit from 0 to 50 C, then press Button 2 (GPIO 33) once to confirm it. The
limit is shown on the OLED and is required before the over-temperature alarm
is enabled. Press Button 1 (GPIO 32) to reset the limit to 0 C and configure
it again. The selected limit is held in memory only and must be configured
again after a reboot.