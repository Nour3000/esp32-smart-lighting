#include "config.h"
#include "DHT.h"
#include <LiquidCrystal_I2C.h>
#include <Arduino.h>
#include <WiFi.h>
#include <FirebaseClient.h>
#include <WiFiClientSecure.h>

void asyncCB(AsyncResult &aResult);
void printResult(AsyncResult &aResult);
void printError(int code, const String &msg);

DefaultNetwork network;
LegacyToken legacy_token(DATABASE_SECRET);
FirebaseApp app;
RealtimeDatabase Database;
WiFiClientSecure ssl_client;
using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client, getNetwork(network));

DHT dht(5, DHT22);
LiquidCrystal_I2C lcd(0x27, 16, 2);

const int brocheLDR       = 32;
const int brocheLED       = 4;
const int brocheMouvement = 23;

bool maintienActif            = false;
unsigned long debutMaintien   = 0;
const unsigned long dureeMaintien = 30000;

const unsigned long FIREBASE_PUSH_MS = 2000;
unsigned long lastFirebase = 0;

void setup() {
  Serial.begin(115200);
  delay(200);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected: ");
  Serial.println(WiFi.localIP());

  ssl_client.setInsecure();
  initializeApp(aClient, app, getAuth(legacy_token));
  app.getApp<RealtimeDatabase>(Database);
  Database.url(DATABASE_URL);

  pinMode(brocheLED, OUTPUT);
  pinMode(brocheMouvement, INPUT);
  lcd.init();
  lcd.backlight();
  dht.begin();

  if (!Database.set<bool>(aClient, "/LED_Status", false))
    printError(aClient.lastError().code(), aClient.lastError().message());

  delay(500);
}

void loop() {
  app.loop();
  Database.loop();

  float temperature     = dht.readTemperature();
  float humidite        = dht.readHumidity();
  int   valeurLDR       = analogRead(brocheLDR);
  bool  mouvementDetecte = digitalRead(brocheMouvement);

  int    puissanceLED  = 0;
  bool   alerteActive  = false;
  String messageAlerte = "";

  if (temperature < 0 && humidite > 95) {
    puissanceLED = 255;
    alerteActive = true;
    messageAlerte = "Alerte Brouillard";
  } else if (temperature < 2 && humidite > 90) {
    puissanceLED = 204;
    alerteActive = true;
    messageAlerte = "Alerte Brume";
  } else {
    if (valeurLDR >= 800) {
      puissanceLED  = 0;
      maintienActif = false;
    } else if (valeurLDR >= 500) {
      if (mouvementDetecte) {
        puissanceLED  = 153;
        maintienActif = true;
        debutMaintien = millis();
      } else if (maintienActif && (millis() - debutMaintien < dureeMaintien)) {
        puissanceLED = 153;
      } else {
        puissanceLED  = 102;
        maintienActif = false;
      }
    } else if (valeurLDR >= 200) {
      if (mouvementDetecte) {
        puissanceLED  = 204;
        maintienActif = true;
        debutMaintien = millis();
      } else if (maintienActif && (millis() - debutMaintien < dureeMaintien)) {
        puissanceLED = 204;
      } else {
        puissanceLED  = 153;
        maintienActif = false;
      }
    } else {
      if (mouvementDetecte) {
        puissanceLED  = 255;
        maintienActif = true;
        debutMaintien = millis();
      } else if (maintienActif && (millis() - debutMaintien < dureeMaintien)) {
        puissanceLED = 255;
      } else {
        puissanceLED  = 204;
        maintienActif = false;
      }
    }
  }

  analogWrite(brocheLED, puissanceLED);

  static unsigned long dernierRefresh = 0;
  if (millis() - dernierRefresh > 500) {
    dernierRefresh = millis();
    lcd.clear();
    if (alerteActive) {
      lcd.setCursor(0, 0);
      lcd.print(messageAlerte);
      lcd.setCursor(0, 1);
      lcd.print("T:");
      lcd.print(temperature, 1);
      lcd.print("C H:");
      lcd.print(humidite, 1);
      lcd.print("%");
    } else {
      lcd.setCursor(0, 0);
      lcd.print("T:");
      lcd.print(temperature, 1);
      lcd.print("C H:");
      lcd.print(humidite, 1);
      lcd.print("%");
      lcd.setCursor(0, 1);
      lcd.print("Mov:");
      lcd.print(mouvementDetecte ? "On" : "Off");
      lcd.print(" LED:");
      lcd.print((puissanceLED * 100) / 255);
      lcd.print("%");
    }
  }

  Serial.println("donnees capteurs :");
  Serial.print("temperature: "); Serial.print(temperature, 1); Serial.println(" C");
  Serial.print("humidite:    "); Serial.print(humidite, 1);    Serial.println(" %");
  Serial.print("luminosite:  "); Serial.print(valeurLDR);      Serial.println(" lx");
  Serial.print("mouvement:   "); Serial.println(mouvementDetecte ? "detecte" : "aucun");
  Serial.print("puissance led: "); Serial.print((puissanceLED * 100) / 255); Serial.println(" %");

  if (millis() - lastFirebase >= FIREBASE_PUSH_MS) {
    lastFirebase = millis();
    if (!Database.set<float>(aClient, "/DHT22/Temp", temperature))
      printError(aClient.lastError().code(), aClient.lastError().message());
    if (!Database.set<float>(aClient, "/DHT22/Humidity", humidite))
      printError(aClient.lastError().code(), aClient.lastError().message());
  }

  delay(500);
}

void asyncCB(AsyncResult &aResult) {
  printResult(aResult);
}

void printResult(AsyncResult &aResult) {
  if (aResult.isEvent())
    Firebase.printf("Event: %s, msg: %s, code: %d\n",
                    aResult.uid().c_str(),
                    aResult.appEvent().message().c_str(),
                    aResult.appEvent().code());
  if (aResult.isDebug())
    Firebase.printf("Debug: %s, msg: %s\n",
                    aResult.uid().c_str(),
                    aResult.debug().c_str());
  if (aResult.isError())
    Firebase.printf("Error: %s, msg: %s, code: %d\n",
                    aResult.uid().c_str(),
                    aResult.error().message().c_str(),
                    aResult.error().code());
  if (aResult.available())
    Firebase.printf("Result: %s, payload: %s\n",
                    aResult.uid().c_str(),
                    aResult.c_str());
}

void printError(int code, const String &msg) {
  Firebase.printf("Error, msg: %s, code: %d\n", msg.c_str(), code);
}
