#pragma once
// ===== Configuration du lecteur RFID (coffre du cirque) =====

// Wi-Fi du réseau de la salle
#define WIFI_SSID     "CirqueNet"
#define WIFI_PASS     "changeme"

// Broker MQTT (Mosquitto), port MQTT classique (pas le port WebSocket)
#define MQTT_HOST     "10.122.6.193"
#define MQTT_PORT     1883
#define MQTT_USER     ""        // vide = connexion anonyme
#define MQTT_PASSWORD ""
#define MQTT_PREFIX   "cirque"  // même préfixe que le portail

// Étiquettes (UID) acceptées : le masque, et idéalement une étiquette de secours.
// Pour connaître l'UID d'une étiquette : l'approcher du lecteur, puis lire le moniteur série
// ou la commande :  mosquitto_sub -h <broker> -t cirque/rfid/uid -v
// Format : octets en hexadécimal séparés par ":" (majuscules). Remplacer les exemples !
#define UID_LIST "04:A1:B2:C3:D4:E5:F6", "AA:BB:CC:DD"

// ---- Branchement (ESP32 DevKit, bus SPI "VSPI") ----
#define PIN_SS        5         // RC522 : SDA / SS
#define PIN_SCK       18        // RC522 : SCK
#define PIN_MOSI      23        // RC522 : MOSI
#define PIN_MISO      19        // RC522 : MISO
#define PIN_RST       22        // RC522 : RST
#define PIN_LED_RED   25        // LED rouge (désarmé / erreur) + résistance 220 ohms
#define PIN_LED_GREEN 26        // LED verte (armé / validé)    + résistance 220 ohms
#define PIN_BUZZER    27        // buzzer ACTIF (il sonne dès qu'on lui donne du courant), -1 = aucun

// Gâche électrique ou relais qui ouvre le coffre une fois le masque validé (-1 = aucun)
#define PIN_RELAY     -1
#define RELAY_ACTIVE_HIGH 1
#define RELAY_PULSE_MS    3000  // durée d'ouverture

// 1 = le lecteur démarre armé (test sur table). Mettre 0 en salle : il s'arme après l'appel du 404.
#define ARMED_AT_FIRST_BOOT 0
