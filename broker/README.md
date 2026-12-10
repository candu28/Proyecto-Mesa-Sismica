# Broker MQTT Local — Eclipse Mosquitto

Configuración lista para operar en una red local (LAN / Wi-Fi 2.4 GHz) entre el nodo **ESP32-C3 Super Mini** y el backend **FastAPI**.

## Arranque rápido

### Windows (PowerShell)
1. Instala [Eclipse Mosquitto](https://mosquitto.org/download/) (por defecto en `C:\Program Files\mosquitto`).
2. Permite el puerto **TCP 1883** en el Firewall de Windows para redes privadas.
3. Arranca el broker usando el archivo de configuración de esta carpeta:

```powershell
& "C:\Program Files\mosquitto\mosquitto.exe" -c .\broker\mosquitto.conf -v
```

### Linux / macOS
```bash
mosquitto -c ./broker/mosquitto.conf -v
```

## Verificación rápida (prueba local)

En una terminal, suscríbete a todos los tópicos de la mesa:
```bash
mosquitto_sub -h 127.0.0.1 -p 1883 -t "mesa/#" -v
```

En otra terminal, publica un comando de prueba:
```bash
mosquitto_pub -h 127.0.0.1 -p 1883 -t "mesa/comando" -q 1 -m '{"action":"ping","cmd_id":1}'
```

Si el mensaje aparece en la primera terminal, el broker está operativo en LAN. Recuerda actualizar `MQTT_BROKER_IP` en [`firmware/mesa_sismica_esp32/config.h`](../firmware/mesa_sismica_esp32/config.h) con la IP local de la PC donde corre Mosquitto.
