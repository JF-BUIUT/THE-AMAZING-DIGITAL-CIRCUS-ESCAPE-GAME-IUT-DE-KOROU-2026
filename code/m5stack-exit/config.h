#pragma once
// ===== Configuration de la porte EXIT (M5Stack) =====

// Wi-Fi : le MÊME réseau que le Raspberry Pi (c'est lui qui héberge Mosquitto). Le M5Stack ne gère que le Wi-Fi 2,4 GHz,
// avec mot de passe simple (WPA2-Personnel) : pas de Wi-Fi d'entreprise ni de page de connexion. Sans ça, utiliser le partage de connexion d'un téléphone ou d'un PC.
// À REMPLIR avant de téléverser :
#define WIFI_SSID     "NOM_DU_WIFI"
#define WIFI_PASS     "MOT_DE_PASSE_DU_WIFI"

// Adresse fixe du M5 : évite que le réseau lui donne la même adresse que le Pi (10.122.6.193). 0 = adresse automatique.
// Choisir une adresse libre du réseau du Pi (10.122.0.0 à 10.122.7.255, masque 255.255.248.0).
#define M5_STATIC_IP  1
#define M5_IP         "10.122.7.250"
#define M5_GATEWAY    "10.122.0.1"
#define M5_SUBNET     "255.255.248.0"
#define M5_DNS        "10.122.0.1"

// Broker MQTT = le Raspberry Pi (Mosquitto), port MQTT classique 1883 (pas le port WebSocket 9001)
#define MQTT_HOST     "10.122.6.193"
#define MQTT_PORT     1883
#define MQTT_USER     ""        // vide = connexion anonyme
#define MQTT_PASSWORD ""
#define MQTT_PREFIX   "cirque"  // même préfixe que le portail (?prefix=...)

// 1 = maintenir A + C pendant 2 s sur l'écran éteint lance une partie (pratique pour tester sans MQTT)
// Mettre 0 une fois installé en salle.
#define LOCAL_TEST_START 1

// Volume du haut-parleur (0-255)
#define SOUND_VOLUME  200
// Luminosité de l'écran pendant le jeu (0-255)
#define SCREEN_BRIGHTNESS 180
