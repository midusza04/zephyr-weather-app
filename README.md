# Stacja Pogodowa w Zephyr RTOS z użyciem `native_sim`

## Opis projektu

Projekt realizuje symulowaną stację pogodową w systemie **Zephyr RTOS** z wykorzystaniem **`native_sim`**.  
Aplikacja nie wymaga żadnego fizycznego sprzętu i działa w pełni w środowisku symulacyjnym.

System zawiera:
- dwa własne, symulowane sensory:
  - sensor temperatury,
  - sensor wilgotności,
- dostęp do danych przez **Zephyr Sensor API**,
- wysyłanie danych z sensorów przez **MQTT**,
- logikę **reconnect** po utracie połączenia,
- **buforowanie offline** próbek przy niedostępności brokera,
- ponowną wysyłkę zbuforowanych danych po odzyskaniu połączenia.

---

## Cel projektu

Celem projektu jest nauka abstrakcji i mechanizmów dostępnych w **Zephyr RTOS** bez użycia rzeczywistego hardware'u.  
Aplikacja została zrealizowana jako **standalone application** dla Zephyra i uruchamiana jest na symulowanym targetcie `native_sim`.

---

## Szybkie uruchomienie

### 1. Uruchom lokalny broker MQTT
W pierwszym terminalu:

```bash
mosquitto -p 1883 -v
```

### 2. Uruchom subskrypcję MQTT
W drugim terminalu:

```bash
mosquitto_sub -h localhost -p 1883 -t weather/station1/data
```

### 3. Zbuduj aplikację
W katalogu projektu:

```bash
west build -p always -b native_sim . -- -DEXTRA_CONF_FILE=overlay-nsos.conf
```

### 4. Uruchom aplikację

```bash
./build/zephyr/zephyr.exe
```

---

## Architektura projektu

Projekt został podzielony na kilka modułów.

### 1. Symulowane sensory

Zaimplementowano dwa osobne sensory:
- `temperature_sensor` - sensor temperatury,
- `humidity_sensor` - sensor wilgotności.

Każdy z nich:
- jest własnym driverem Zephyra,
- posiada własne API,
- jest spięty z Devicetree,
- korzysta z Sensor API.

### 2. Publisher MQTT

Moduł publishera odpowiada za:
- inicjalizację klienta MQTT,
- zestawienie połączenia z brokerem,
- publikację danych z sensorów,
- utrzymywanie połączenia MQTT,
- obsługę reconnect po utracie połączenia.

### 3. Bufor offline

Moduł `offline_buffer` odpowiada za:
- przechowywanie próbek pogodowych w kolejce FIFO,
- buforowanie danych przy braku połączenia,
- ponowną wysyłkę po przywróceniu połączenia,
- politykę **drop oldest** przy przepełnieniu kolejki.

### 4. Główna aplikacja

Pętla główna:
- odczytuje dane z obu sensorów,
- tworzy próbkę danych,
- wysyła próbkę do brokera, jeśli połączenie jest aktywne,
- zapisuje próbkę do bufora offline, jeśli broker jest niedostępny,
- opróżnia bufor po odzyskaniu połączenia.

---

## Struktura repozytorium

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

## Środowisko uruchomieniowe

Projekt został przygotowany i uruchamiany w środowisku:

- **Windows + WSL2**
- **Ubuntu w WSL2**
- **Zephyr RTOS**
- **`native_sim`**

---

## Wymagane zależności

Instalacja lokalnego brokera i narzędzi MQTT:

```bash
sudo apt update
sudo apt install -y mosquitto mosquitto-clients
```

Należy również mieć poprawnie skonfigurowane środowisko Zephyra i możliwość budowania projektu przez `west`.

---

## Konfiguracja budowania

Projekt korzysta z targetu `native_sim` oraz trybu **offloaded sockets**.

Plik `overlay-nsos.conf` włącza obsługę hostowych socketów dla `native_sim`, dzięki czemu aplikacja może komunikować się z lokalnym brokerem MQTT bez konfiguracji wirtualnego interfejsu TAP.

---

## Uruchomienie krok po kroku

### Krok 1 — uruchom lokalny broker MQTT

W terminalu 1:

```bash
mosquitto -p 1883 -v
```

### Krok 2 — uruchom subskrypcję danych

W terminalu 2:

```bash
mosquitto_sub -h localhost -p 1883 -t weather/station1/data
```

### Krok 3 — zbuduj aplikację

W terminalu 3, w katalogu projektu:

```bash
west build -p always -b native_sim . -- -DEXTRA_CONF_FILE=overlay-nsos.conf
```

### Krok 4 — uruchom aplikację

```bash
./build/zephyr/zephyr.exe
```

---

## Oczekiwane działanie

Po starcie aplikacja:
- inicjalizuje oba sensory,
- zestawia połączenie z brokerem MQTT,
- cyklicznie odczytuje temperaturę i wilgotność,
- publikuje kolejne próbki.

Przykładowy log aplikacji:

```text
Devices are ready
MQTT connected!
Publisher connected
Published sensor data live: temperature=20.25 C, humidity=16.40 %
Published sensor data live: temperature=20.50 C, humidity=17.60 %
```

Przykładowy odebrany payload MQTT:

```json
{
  "timestamp":2320,
  "device_id":"simulated sensors",
  "temperature":20.25,
  "humidity":16.40
}
```

---

## Obsługa utraty połączenia

W przypadku utraty połączenia z brokerem:
- publikacja live przestaje działać,
- kolejne próbki trafiają do bufora offline,
- aplikacja okresowo podejmuje próby reconnect.

Po odzyskaniu połączenia:
- zbuforowane próbki są wysyłane,
- aplikacja wraca do normalnej pracy.

---

## Bufor offline

Próbki offline przechowywane są w kolejce `k_msgq` systemu Zephyr.

Właściwości bufora:
- stała maksymalna liczba próbek,
- kolejka typu FIFO,
- polityka **drop oldest** przy przepełnieniu (kiedy pojawia się nowa próbka a kolejka jest pełna, to usuwana jest najstarsza próbka z początku kolejki, a nowa próbka dodawana jest na końcu)

---

## Podsumowanie

Projekt pokazuje, jak zbudować kompletną, bezsprzętową aplikację w **Zephyr RTOS** z użyciem:

- `native_sim`,
- własnych driverów sensorów,
- **Sensor API**,
- komunikacji **MQTT**,
- logiki reconnect,
- buforowania offline.
