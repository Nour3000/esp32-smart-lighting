/*
 * config.example.h — credentials template
 *
 * Copy this file to `config.h` in the same folder and fill in your own values.
 * `config.h` is excluded from version control via .gitignore.
 */

#ifndef CONFIG_H
#define CONFIG_H

// Wi-Fi network the ESP32 will join
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"

// Firebase Realtime Database endpoint
// Format: https://<project-id>-default-rtdb.<region>.firebasedatabase.app/
// or:     https://<project-id>-default-rtdb.firebaseio.com/
#define DATABASE_URL    "https://YOUR_PROJECT_ID-default-rtdb.firebaseio.com/"

// Legacy database secret (Firebase console -> Project Settings -> Service accounts -> Database secrets)
#define DATABASE_SECRET "YOUR_FIREBASE_DATABASE_SECRET"

#endif // CONFIG_H
