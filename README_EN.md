# Weather Station in Zephyr RTOS using `native_sim`

## Project overview

This project implements a simulated weather station in **Zephyr RTOS** using **`native_sim`**.
The application does not require any physical hardware and runs fully in a simulated environment.

The system includes:
- two custom, simulated sensors:
  - temperature sensor,
  - humidity sensor,
- data access via the **Zephyr Sensor API**,
- sending sensor data via **MQTT**,
- **reconnect** logic after losing the connection,
- **offline buffering** of samples when the broker is unavailable,
- re-sending buffered data after the connection is restored.

---

## Project goal

The goal of this project is to learn the abstractions and mechanisms available in **Zephyr RTOS** without using real hardware.
The application is implemented as a **standalone Zephyr application** and is run on the simulated `native_sim` target.

---

## Quick start

### 1. Start a local MQTT broker
In the first terminal:

```bash
mosquitto -p 1883 -v
```

### 2. Start an MQTT subscription
In the second terminal:

```bash
mosquitto_sub -h localhost -p 1883 -t weather/station1/data
```

### 3. Build the application
In the project directory:

```bash
west build -p always -b native_sim . -- -DEXTRA_CONF_FILE=overlay-nsos.conf
```

### 4. Run the application

```bash
./build/zephyr/zephyr.exe
```

---

## Project architecture

The project is split into several modules.

### 1. Simulated sensors

Two separate sensors were implemented:
- `temperature_sensor` — temperature sensor,
- `humidity_sensor` — humidity sensor.

Each of them:
- is a custom Zephyr driver,
- has its own API,
- is wired through Devicetree,
- uses the Sensor API.

### 2. MQTT publisher

The publisher module is responsible for:
- initializing the MQTT client,
- establishing a connection to the broker,
- publishing sensor data,
- maintaining the MQTT connection,
- handling reconnect after a lost connection.

### 3. Offline buffer

The `offline_buffer` module is responsible for:
- storing weather samples in a FIFO queue,
- buffering data when the connection is down,
- re-sending data after the connection is restored,
- a **drop oldest** policy when the queue overflows.

### 4. Main application

The main loop:
- reads data from both sensors,
- creates a data sample,
- sends the sample to the broker if the connection is active,
- stores the sample in the offline buffer if the broker is unavailable,
- flushes the buffer after the connection is restored.

---

## Repository structure

```text
weather-station-app/
├── CMakeLists.txt
├── prj.conf
├── overlay-nsos.conf
├── app.overlay
├── README.md
├── src/
│   └── main.c
├── lib/
│   ├── publisher/
│   │   ├── publisher.h
│   │   └── publisher.c
│   └── offline_buffer/
│       ├── offline_buffer.h
│       └── offline_buffer.c
└── modules/
    └── weather_sensors/
        ├── CMakeLists.txt
        ├── Kconfig
        ├── zephyr/
        │   └── module.yml
        ├── drivers/
        │   ├── CMakeLists.txt
        │   ├── Kconfig
        │   ├── temperature_sensor/
        │   │   ├── CMakeLists.txt
        │   │   ├── Kconfig
        |   |   ├── temperature_sensor.h
        │   │   └── temperature_sensor.c
        │   └── humidity_sensor/
        │       ├── CMakeLists.txt
        │       ├── Kconfig
        |       ├── humidity_sensor.h
        │       └── humidity_sensor.c
        └── dts/
            └── bindings/
                └── sensor/
                    ├── custom,temperature_sensor.yaml
                    └── custom,humidity_sensor.yaml
```

---

## Runtime environment

The project was prepared and run in the following environment:

- **Windows + WSL2**
- **Ubuntu in WSL2**
- **Zephyr RTOS**
- **`native_sim`**

---

## Required dependencies

Install the local broker and MQTT tools:

```bash
sudo apt update
sudo apt install -y mosquitto mosquitto-clients
```

You also need a correctly configured Zephyr environment and the ability to build the project with `west`.

---

## Build configuration

The project uses the `native_sim` target and **offloaded sockets** mode.

The `overlay-nsos.conf` file enables host sockets for `native_sim`, so the application can communicate with the local MQTT broker without configuring a virtual TAP interface.

---

## Step-by-step run

### Step 1 — start a local MQTT broker

Terminal 1:

```bash
mosquitto -p 1883 -v
```

### Step 2 — subscribe to the data

Terminal 2:

```bash
mosquitto_sub -h localhost -p 1883 -t weather/station1/data
```

### Step 3 — build the application

Terminal 3, in the project directory:

```bash
west build -p always -b native_sim . -- -DEXTRA_CONF_FILE=overlay-nsos.conf
```

### Step 4 — run the application

```bash
./build/zephyr/zephyr.exe
```

---

## Expected behavior

After startup, the application:
- initializes both sensors,
- connects to the MQTT broker,
- periodically reads temperature and humidity,
- publishes subsequent samples.

Example application log:

```text
Devices are ready
MQTT connected!
Publisher connected
Published sensor data live: temperature=20.25 C, humidity=16.40 %
Published sensor data live: temperature=20.50 C, humidity=17.60 %
```

Example received MQTT payload:

```json
{
  "timestamp":2320,
  "device_id":"simulated sensors",
  "temperature":20.25,
  "humidity":16.40
}
```

---

## Handling connection loss

When the connection to the broker is lost:
- live publishing stops working,
- subsequent samples are stored in the offline buffer,
- the application periodically attempts to reconnect.

After the connection is restored:
- buffered samples are sent,
- the application returns to normal operation.

---

## Offline buffer

Offline samples are stored in a Zephyr `k_msgq` queue.

## Summary

This project demonstrates how to build a complete hardware-free Zephyr RTOS application using: 
- `native_sim`,
- own sensor drivers,
- **Sensor API**,
- **MQTT**,
- reconnect logic,
- offline buffer.
