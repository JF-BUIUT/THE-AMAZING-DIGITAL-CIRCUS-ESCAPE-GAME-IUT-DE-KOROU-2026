// =====================================================================
//  LE COFFRE DU CIRQUE — étape 3 de l'escape game « Le Cirque Numérique Incroyable »
//  Matériel : ESP32 DevKit + lecteur RFID RC522 (3,3 V !), 2 LED, buzzer actif (option), relais (option).
//  Bibliothèques : MFRC522 (de GithubCommunity / miguelbalboa), PubSubClient.
//
//  Fonctionnement :
//    - DÉSARMÉ (LED rouge fixe) : le lecteur ignore le masque. Il s'arme tout seul quand le
//      téléphone publie « 404 » (cirque/telephone/appel), ou sur ordre du maître du jeu.
//    - ARMÉ (LED verte qui clignote) : le bon masque est accepté, un mauvais objet fait
//      clignoter la LED rouge et sonner un bip grave.
//    - VALIDÉ (LED verte fixe) : publie cirque/rfid/scan = masque_ok (le M5Stack démarre),
//      et ouvre éventuellement la gâche du coffre.
//  Si le masque est déjà posé sur le lecteur quand il s'arme, il est accepté aussitôt.
//
//  MQTT (préfixe configurable, "cirque" par défaut) :
//    écoute   cirque/rfid/cmd          armer | desarmer | reset | valider | test
//             cirque/telephone/appel   404  -> arme le lecteur
//    publie   cirque/rfid/etat         desarme | arme | valide | hors_ligne   (retenu)
//             cirque/rfid/scan         masque_ok | inconnu
//             cirque/rfid/uid          UID de chaque étiquette présentée (pour les repérer)
//             cirque/rfid/evenement    arme_par_telephone, trop_tot, valide, ...
//  Ne JAMAIS publier les commandes avec l'option « retenu » (-r).
// =====================================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Preferences.h>
#include "config.h"

static const char* VALID_UIDS[] = { UID_LIST };
static const int N_VALID = sizeof(VALID_UIDS) / sizeof(VALID_UIDS[0]);

static MFRC522 rfid(PIN_SS, PIN_RST);
static WiFiClient net;
static PubSubClient mqtt(net);
static Preferences prefs;

enum Mode : uint8_t { M_DESARME = 0, M_ARME = 1, M_VALIDE = 2 };
static Mode mode = M_DESARME;

static char tCmd[48], tTel[48], tEtat[48], tScan[48], tUid[48], tEvt[48];
static char lastUid[32] = "";
static uint32_t lastSeenAt = 0, wrongUntil = 0, beepUntil = 0, relayOffAt = 0;
static uint32_t lastPoll = 0, lastWatchdog = 0, lastWifi = 0, lastMqtt = 0, testUntil = 0;

static const char* modeName() {
  switch (mode) { case M_ARME: return "arme"; case M_VALIDE: return "valide"; default: return "desarme"; }
}

static void publishState() { if (mqtt.connected()) mqtt.publish(tEtat, modeName(), true); }
static void publishEvent(const char* e) { Serial.printf("[evenement] %s\n", e); if (mqtt.connected()) mqtt.publish(tEvt, e); }

static void beep(uint16_t ms) {
#if PIN_BUZZER >= 0
  digitalWrite(PIN_BUZZER, HIGH); beepUntil = millis() + ms;
#endif
}

static void relay(bool on) {
#if PIN_RELAY >= 0
  digitalWrite(PIN_RELAY, (on == (RELAY_ACTIVE_HIGH != 0)) ? HIGH : LOW);
#endif
}

static void setMode(Mode m) {
  mode = m;
  prefs.putUChar("mode", (uint8_t)m);            // survit à une coupure de courant en pleine partie
  publishState();
  Serial.printf("[mode] %s\n", modeName());
}

static bool isValidUid(const char* uid) {
  for (int i = 0; i < N_VALID; i++) if (!strcasecmp(uid, VALID_UIDS[i])) return true;
  return false;
}

static void validate() {
  setMode(M_VALIDE);
  if (mqtt.connected()) mqtt.publish(tScan, "masque_ok");
  publishEvent("valide");
  beep(150);
#if PIN_RELAY >= 0
  relay(true); relayOffAt = millis() + RELAY_PULSE_MS;
#endif
}

static void handleTag(const char* uid) {
  uint32_t now = millis();
  bool fresh = strcmp(uid, lastUid) != 0 || (now - lastSeenAt) > 700;     // nouvelle présentation (et non la même étiquette qui reste posée)
  lastSeenAt = now; strlcpy(lastUid, uid, sizeof lastUid);
  if (fresh) {
    Serial.printf("[uid] %s\n", uid);
    if (mqtt.connected()) mqtt.publish(tUid, uid);
  }
  if (mode == M_VALIDE) return;
  bool ok = isValidUid(uid);
  if (mode == M_DESARME) {
    if (fresh && ok) { publishEvent("trop_tot"); wrongUntil = now + 500; beep(80); }     // le masque est posé avant l'appel : on l'ignore
    return;
  }
  if (ok) { validate(); return; }                                          // armé et bon masque
  if (fresh) {                                                             // armé et mauvais objet
    if (mqtt.connected()) mqtt.publish(tScan, "inconnu");
    publishEvent("inconnu");
    wrongUntil = now + 900; beep(350);
  }
}

static void onMessage(char* topic, byte* payload, unsigned int len) {
  char msg[32]; if (len > sizeof(msg) - 1) len = sizeof(msg) - 1;
  for (unsigned i = 0; i < len; i++) msg[i] = (char)tolower(payload[i]);
  msg[len] = 0;
  while (len && (msg[len - 1] == ' ' || msg[len - 1] == '\n' || msg[len - 1] == '\r')) msg[--len] = 0;

  if (!strcmp(topic, tTel)) {
    if (!strcmp(msg, "404") && mode == M_DESARME) { setMode(M_ARME); publishEvent("arme_par_telephone"); beep(60); }
    return;
  }
  if (strcmp(topic, tCmd)) return;
  if (!strcmp(msg, "armer"))          { if (mode != M_VALIDE) { setMode(M_ARME); publishEvent("arme_par_mj"); } }
  else if (!strcmp(msg, "desarmer"))  { setMode(M_DESARME); }
  else if (!strcmp(msg, "reset"))     { setMode(M_DESARME); relay(false); relayOffAt = 0; lastUid[0] = 0; publishEvent("reset"); }
  else if (!strcmp(msg, "valider"))   { validate(); }
  else if (!strcmp(msg, "test"))      { testUntil = millis() + 1500; beep(100); }
}

static void ensureNetwork(uint32_t now) {
  if (WiFi.status() != WL_CONNECTED) { if (now - lastWifi > 10000) { lastWifi = now; WiFi.reconnect(); } return; }
  if (mqtt.connected() || now - lastMqtt < 5000) return;
  lastMqtt = now;
  char id[24]; snprintf(id, sizeof id, "rfid-%04X", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
  bool ok = (MQTT_USER[0])
    ? mqtt.connect(id, MQTT_USER, MQTT_PASSWORD, tEtat, 0, true, "hors_ligne")
    : mqtt.connect(id, tEtat, 0, true, "hors_ligne");
  if (ok) { mqtt.subscribe(tCmd); mqtt.subscribe(tTel); publishState(); Serial.println("[mqtt] connecte"); }
}

static void updateOutputs(uint32_t now) {
  bool red = false, green = false;
  if (testUntil && now < testUntil) { red = green = true; }
  else if (now < wrongUntil)        { red = (now / 100) & 1; }
  else switch (mode) {
    case M_DESARME: red = true; break;
    case M_ARME:    green = (now / 500) & 1; break;
    case M_VALIDE:  green = true; break;
  }
  digitalWrite(PIN_LED_RED, red ? HIGH : LOW);
  digitalWrite(PIN_LED_GREEN, green ? HIGH : LOW);
#if PIN_BUZZER >= 0
  if (beepUntil && now >= beepUntil) { digitalWrite(PIN_BUZZER, LOW); beepUntil = 0; }
#endif
#if PIN_RELAY >= 0
  if (relayOffAt && now >= relayOffAt) { relay(false); relayOffAt = 0; }
#endif
}

static void pollReader(uint32_t now) {
  if (now - lastPoll < 80) return;
  lastPoll = now;
  byte atqa[2]; byte size = sizeof atqa;
  // WakeupA (et non IsNewCardPresent) : détecte aussi une étiquette qui est DÉJÀ posée et mise en veille
  if (rfid.PICC_WakeupA(atqa, &size) != MFRC522::STATUS_OK) return;
  if (!rfid.PICC_ReadCardSerial()) return;
  char uid[32] = ""; int n = 0;
  for (byte i = 0; i < rfid.uid.size && n < (int)sizeof(uid) - 4; i++) n += snprintf(uid + n, sizeof(uid) - n, i ? ":%02X" : "%02X", rfid.uid.uidByte[i]);
  rfid.PICC_HaltA(); rfid.PCD_StopCrypto1();
  handleTag(uid);
}

static void watchdogReader(uint32_t now) {                 // le RC522 se fige parfois : on le relance s'il ne répond plus
  if (now - lastWatchdog < 5000) return;
  lastWatchdog = now;
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (v == 0x00 || v == 0xFF) { Serial.println("[rc522] ne repond pas, reinitialisation"); rfid.PCD_Init(); }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_RED, OUTPUT); pinMode(PIN_LED_GREEN, OUTPUT);
#if PIN_BUZZER >= 0
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
#endif
#if PIN_RELAY >= 0
  pinMode(PIN_RELAY, OUTPUT); relay(false);
#endif

  snprintf(tCmd,  sizeof tCmd,  "%s/rfid/cmd", MQTT_PREFIX);
  snprintf(tTel,  sizeof tTel,  "%s/telephone/appel", MQTT_PREFIX);
  snprintf(tEtat, sizeof tEtat, "%s/rfid/etat", MQTT_PREFIX);
  snprintf(tScan, sizeof tScan, "%s/rfid/scan", MQTT_PREFIX);
  snprintf(tUid,  sizeof tUid,  "%s/rfid/uid", MQTT_PREFIX);
  snprintf(tEvt,  sizeof tEvt,  "%s/rfid/evenement", MQTT_PREFIX);

  prefs.begin("rfid", false);
  mode = (Mode)prefs.getUChar("mode", ARMED_AT_FIRST_BOOT ? M_ARME : M_DESARME);   // reprise après coupure de courant
  if (mode > M_VALIDE) mode = M_DESARME;

  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_SS);
  rfid.PCD_Init();
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.printf("[rc522] version 0x%02X %s\n", v, (v == 0x00 || v == 0xFF) ? "(NON DETECTE : verifier le cablage)" : "(ok)");
  Serial.printf("[mode] %s au demarrage, %d etiquette(s) acceptee(s)\n", modeName(), N_VALID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(128);
  mqtt.setSocketTimeout(2);
  mqtt.setKeepAlive(15);
}

void loop() {
  uint32_t now = millis();
  ensureNetwork(now);
  mqtt.loop();
  pollReader(now);
  watchdogReader(now);
  updateOutputs(now);
}
