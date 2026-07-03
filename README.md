<div align="center">

# ESP32 Smart Street Lighting

### Éclairage public adaptatif — fusion de capteurs, commande PWM, télémétrie Firebase et supervision Node-RED

*Adaptive public lighting — sensor fusion, PWM control, Firebase telemetry & remote Node-RED supervision.*

<br>

![ESP32](https://img.shields.io/badge/ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![Arduino](https://img.shields.io/badge/Arduino-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![Firebase](https://img.shields.io/badge/Firebase_RTDB-FFCA28?style=for-the-badge&logo=firebase&logoColor=black)
![Node-RED](https://img.shields.io/badge/Node--RED-8F0000?style=for-the-badge&logo=nodered&logoColor=white)

<br>

`IoT` · `Sensor Fusion` · `PWM` · `Cloud Telemetry` · `Realtime Dashboard` · `Embedded C++`

</div>

---

<div align="center">
  <img src="docs/images/hardware_day.jpg" alt="Prototype en plein jour — LEDs éteintes" width="46%"/>
  <img src="docs/images/hardware_night_motion.jpg" alt="Prototype la nuit avec détection de mouvement — LEDs à 100%" width="46%"/>
  <br>
  <sub><i>À gauche : comportement en plein jour — LEDs éteintes (LDR ≥ 800). À droite : nuit avec mouvement détecté — LEDs à 100 %.</i></sub>
</div>

---

## En bref / At a glance

Un lampadaire public consomme la même puissance à 3h du matin dans une rue vide qu'à 21h en heure de pointe. Ce projet répond à ce problème avec un nœud IoT autonome construit autour d'un ESP32 : la luminosité de la LED s'adapte en temps réel à la lumière ambiante, à la présence humaine et aux conditions météorologiques — sans aucune configuration distante, et sans jamais laisser la lampe à pleine puissance toute la nuit.

> An ESP32 node that reads ambient light, detects human presence, and monitors temperature and humidity to decide in real time how bright a public lamp should be — entirely on-device, with cloud telemetry and remote supervision as a bonus.

| | |
|---|---|
| **Capteurs** | LDR (luminosité) · PIR HC-SR501 (présence) · DHT22 (température + humidité) |
| **Actuateur** | LED PWM 8 bits — 5 niveaux de puissance |
| **Affichage local** | LCD 16×2 I²C — données en temps réel |
| **Cloud** | Firebase Realtime Database — télémétrie toutes les 2 s |
| **Supervision** | Node-RED — dashboard + commande à distance |

---

## Démonstration / Demo

<div align="center">
  <img src="docs/images/wokwi_simulation.png" alt="Simulation Wokwi — crépuscule, LED à 80%" width="72%"/>
  <br>
  <sub><i>Simulation Wokwi : conditions crépusculaires (LDR = 69 lx), aucun mouvement → LED à 80 %.</i></sub>
</div>

<br>

<div align="center">
  <img src="docs/images/hardware_night_idle.jpg" alt="Prototype la nuit sans mouvement — LED1 à 40%" width="55%"/>
  <br>
  <sub><i>Nuit, aucun mouvement : LED1 à 40 % (niveau veille), LED2 éteinte.</i></sub>
</div>

---

## Logique d'éclairage / Lighting logic

La décision se prend en deux étapes à chaque cycle de 500 ms.

**Étape 1 — Override météo.** Des conditions de brouillard ou de brume forcent la lampe à une luminosité fixe élevée, indépendamment de la lumière ambiante ou du mouvement. La sécurité routière passe avant l'économie d'énergie.

| Condition | Alerte | LED |
|-----------|--------|:---:|
| T < 0 °C **et** HR > 95 % | Brouillard | 100 % |
| T < 2 °C **et** HR > 90 % | Brume | 80 % |

**Étape 2 — Luminosité adaptative.** Hors alerte météo, la valeur LDR est discrétisée en quatre régimes. Dans chaque régime actif, une détection PIR augmente la puissance au niveau "avec mouvement" et déclenche un **maintien de 30 secondes** : la lampe reste à cette puissance pendant 30 s après la dernière détection, avant de redescendre au niveau veille. Sans ce maintien, la lampe clignoterait à chaque fois que quelqu'un passe et que le PIR reperd le signal.

| Luminosité (LDR) | Régime | Avec mouvement | Veille |
|:---:|---|:---:|:---:|
| ≥ 800 | Jour | 0 % | 0 % |
| 500 – 799 | Aube / crépuscule | 60 % | 40 % |
| 200 – 499 | Soir | 80 % | 60 % |
| < 200 | Nuit profonde | 100 % | 80 % |

---

## Architecture

```
+------------------+        +-------------------+   Wi-Fi   +----------------+
|    Capteurs      |        |       ESP32        | <-------> | Firebase RTDB  |
|                  | -----> |                   |           |                |
|  DHT22 (T + HR)  |        |  lecture capteurs  |           |  /DHT22/Temp   |
|  LDR (lumière)   |        |  logique PWM       |           |  /DHT22/Hum    |
|  PIR (présence)  |        |  affichage LCD     |           |  /LED_Status   |
+------------------+        |  push Firebase     |           +-------+--------+
                            |                   |                   |
+------------------+        +--------+----------+                   v
|  LCD 16×2 I²C   | <------|        |                    +----------------+
+------------------+        |        |                    |   Node-RED     |
                            v        |                    |   dashboard    |
                       +---------+   |                    +----------------+
                       | LED PWM |   |
                       +---------+   |
```

<div align="center">
  <img src="docs/images/nodered_flow.png" alt="Flow Node-RED — requêtes HTTP Firebase, jauges et switch LED" width="72%"/>
  <br>
  <sub><i>Flow Node-RED : requêtes HTTP cadencées vers Firebase, jauges température et humidité, switch de commande manuelle de la LED.</i></sub>
</div>

<br>

<div align="center">
  <img src="docs/images/nodered_dashboard.png" alt="Dashboard Node-RED — Temperature 24.8°C, Humidité 80%, switch LED" width="72%"/>
  <br>
  <sub><i>Dashboard Node-RED : température (24,8 °C), humidité (80 %), historiques et commande distante de la LED.</i></sub>
</div>

<br>

<div align="center">
  <img src="docs/images/firebase_rtdb.png" alt="Firebase Realtime Database — DHT22/Temp: 24.8, DHT22/Humidity: 80, LED_Status: false" width="60%"/>
  <br>
  <sub><i>Firebase Realtime Database : température et humidité mises à jour toutes les 2 s par l'ESP32.</i></sub>
</div>

---

## Matériel / Hardware

| Composant | Référence | Broche ESP32 |
|-----------|-----------|:---:|
| Microcontrôleur | ESP32 DevKit v1 | — |
| Capteur T° + HR | DHT22 | GPIO 5 |
| Capteur luminosité | LDR + pont diviseur 10 kΩ | GPIO 32 |
| Capteur mouvement | HC-SR501 PIR | GPIO 23 |
| Sortie LED | LED haute luminosité | GPIO 4 |
| Afficheur local | LCD 16×2 + PCF8574 I²C (0x27) | SDA / SCL |

---

## Démarrage / Getting started

### Prérequis

- Arduino IDE 2.x + support ESP32 (Espressif)
- Bibliothèques : `FirebaseClient` (mobizt) · `DHT sensor library` (Adafruit) · `LiquidCrystal_I2C`

### Configuration des credentials

```bash
cp src/config.example.h src/config.h
# Remplir src/config.h avec ses propres valeurs
```

```c
#define WIFI_SSID       "votre_ssid"
#define WIFI_PASSWORD   "votre_mot_de_passe"
#define DATABASE_URL    "https://votre-projet-default-rtdb.firebaseio.com/"
#define DATABASE_SECRET "votre_cle_firebase"
```

`config.h` est listé dans `.gitignore` — il ne sera jamais commité.

### Flash

Ouvrir `src/pfa1.ino` dans Arduino IDE → sélectionner **ESP32 Dev Module** → **Upload**. Moniteur série à **115200 baud**.

### Simulation (sans matériel)

Le même code tourne dans [Wokwi](https://wokwi.com/) sans aucun composant physique. Définir `WIFI_SSID = "Wokwi-GUEST"` et `WIFI_PASSWORD = ""` dans `config.h`.

---

## Structure du repo / Repository

```
esp32-smart-lighting/
├── src/
│   ├── pfa1.ino              # Firmware principal
│   └── config.example.h      # Template credentials
├── docs/
│   └── images/               # Photos hardware + captures
├── .gitignore
├── LICENSE
└── README.md
```

---

## Références / References

- [Firebase Realtime Database](https://firebase.google.com/docs/database)
- [FirebaseClient — mobizt](https://github.com/mobizt/FirebaseClient)
- [Node-RED](https://nodered.org/docs/)
- [Wokwi ESP32 simulator](https://wokwi.com/)

<div align="center">
<br>
<sub>Projet de Fin d'Année — ENSIT Tunis · Génie Électrique · 2024–2025</sub>
</div>
