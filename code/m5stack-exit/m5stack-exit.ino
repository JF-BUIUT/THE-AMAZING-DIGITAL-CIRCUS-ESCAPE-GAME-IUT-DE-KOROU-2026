// =====================================================================
//  LA PORTE EXIT — étape 4 de l'escape game « Le Cirque Numérique Incroyable »
//  Matériel : M5Stack Core (Basic / Gray / Core2), 3 boutons A B C.
//  Bibliothèques : M5Unified, PubSubClient.
//
//  Déroulé : écran éteint -> message MQTT -> la porte EXIT traverse l'écran en courant.
//  Trois repères sont dessinés au-dessus des boutons A, B, C. Il faut appuyer sur le bouton
//  AU MOMENT où la porte passe dans son repère. 3 réussites : la porte s'ouvre,
//  « retour au monde réel »... puis un message invite à scanner le QR code affiché
//  sur l'écran principal (le troll se joue sur le portail, pas sur le M5Stack).
//
//  MQTT (préfixe configurable, "cirque" par défaut) :
//    écoute   cirque/m5/cmd        start | reset | gagner | facile | normal | son_on | son_off
//                                  (le portail envoie reset puis start quand les joueurs ont tapé le code du 808)
//             cirque/rfid/scan     masque_ok  -> lance la partie (si un lecteur RFID est branché)
//    publie   cirque/m5/etat       attente | jeu | victoire | hors_ligne   (retenu)
//             cirque/m5/evenement  start_mqtt, hit_1..3, rate_tot, rate_tard, faux, victoire ...
//             cirque/portail/cmd   victoire   (arrête le chrono et lance la fin du portail)
//  Textes sans accents volontairement (polices bitmap du M5Stack, look « années 90 »).
// =====================================================================
#include <M5Unified.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <math.h>
#include "config.h"

// états du jeu : déclarés ici pour que le préprocesseur Arduino les connaisse avant les fonctions
enum State : uint8_t { ST_OFF, ST_BOOT, ST_INTRO, ST_PLAY, ST_WIN };

// ---------------------------------------------------------------------
//  Réglages du jeu (réglés par simulation, voir README.md)
// ---------------------------------------------------------------------
static const int      NEEDED       = 3;                         // réussites nécessaires
static const float    SPEED[3]     = {170, 250, 350};           // vitesse de la porte (px/s) pour la 1re, 2e, 3e réussite
static const float    TOL[3]       = {26, 18, 12};              // demi-largeur du repère (px) : tolérance d'appui
static const uint16_t TURN_MIN[3]  = {0, 1200, 500};            // demi-tours aléatoires de la porte (ms), 0 = jamais
static const uint16_t TURN_MAX[3]  = {0, 2200, 1100};
static const float    X_MIN = 32, X_MAX = 288;                  // trajet du centre de la porte
static const uint16_t CELEBRATE_MS = 750;                       // pause après une réussite
static const uint16_t PENALTY_MS   = 700;                       // blocage des boutons après une erreur
static const uint16_t BOOT_MS      = 1700;
static const uint16_t INTRO_MS     = 4200;
static const uint32_t WIN_REVEAL_MS = 6200;                     // le message final arrive 6,2 s après la victoire (comme le portail)
static const int      SLOT_X[3]    = {53, 160, 267};            // axes des boutons A, B, C

// ---------------------------------------------------------------------
//  Couleurs (RGB565) et outils de dessin
// ---------------------------------------------------------------------
static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
static const uint16_t C_BLACK = 0x0000, C_WHITE = 0xFFFF;
static const uint16_t C_BG     = rgb(27, 11, 46);
static const uint16_t C_FLOOR  = rgb(70, 30, 105);
static const uint16_t C_INK    = rgb(26, 16, 48);
static const uint16_t C_YEL    = rgb(255, 210, 63);
static const uint16_t C_DYEL   = rgb(120, 100, 40);
static const uint16_t C_RED    = rgb(227, 38, 47);
static const uint16_t C_DRED   = rgb(59, 0, 16);
static const uint16_t C_GRN    = rgb(61, 255, 110);
static const uint16_t C_DGRN   = rgb(11, 42, 18);
static const uint16_t C_CREAM  = rgb(255, 244, 214);
static const uint16_t C_PINK   = rgb(255, 107, 139);
static const uint16_t C_PURP   = rgb(123, 44, 191);
static const uint16_t C_BROWN  = rgb(170, 96, 40);
static const uint16_t C_BROWND = rgb(100, 54, 20);
static const uint16_t C_ORANGE = rgb(255, 140, 66);

static M5Canvas canvas(&M5.Display);
static lgfx::LovyanGFX* g = &M5.Display;     // cible de dessin : sprite si possible, écran sinon
static bool useSprite = false;

static void textC(const char* s, int x, int y, const lgfx::IFont* f, int size, uint16_t col) {
  g->setFont(f); g->setTextSize(size); g->setTextColor(col); g->setTextDatum(middle_center); g->drawString(s, x, y);
}
static void textL(const char* s, int x, int y, const lgfx::IFont* f, int size, uint16_t col) {
  g->setFont(f); g->setTextSize(size); g->setTextColor(col); g->setTextDatum(top_left); g->drawString(s, x, y);
}

// ---------------------------------------------------------------------
//  Son : petite file de notes (non bloquante)
// ---------------------------------------------------------------------
struct Note { uint16_t f, d; };
static Note nq[24];
static uint8_t nqHead = 0, nqTail = 0;
static uint32_t nextNoteAt = 0;
static bool soundOn = true;

static void queueNote(uint16_t f, uint16_t d) { uint8_t n = (nqTail + 1) % 24; if (n == nqHead) return; nq[nqTail] = {f, d}; nqTail = n; }
static void clearNotes() { nqHead = nqTail = 0; }
static void updateSound(uint32_t now) {
  if (nqHead == nqTail || now < nextNoteAt) return;
  Note n = nq[nqHead]; nqHead = (nqHead + 1) % 24;
  if (soundOn && n.f) M5.Speaker.tone(n.f, n.d);
  nextNoteAt = now + n.d + 12;
}
static void sfxHit()      { clearNotes(); queueNote(660, 70); queueNote(880, 70); queueNote(1320, 140); }
static void sfxMiss()     { clearNotes(); queueNote(220, 120); queueNote(160, 220); }
static void sfxFanfare()  { clearNotes(); queueNote(523, 100); queueNote(659, 100); queueNote(784, 100); queueNote(1047, 300); }
static void sfxStart()    { clearNotes(); queueNote(392, 90); queueNote(523, 90); queueNote(659, 160); }

// ---------------------------------------------------------------------
//  Réseau / MQTT
// ---------------------------------------------------------------------
static WiFiClient net;
static PubSubClient mqtt(net);
static char tCmd[48], tScan[48], tEtat[48], tEvt[48], tPortailCmd[48];
static bool pendingVictory = false;

// ---------------------------------------------------------------------
//  État du jeu
// ---------------------------------------------------------------------
static State st = ST_OFF;
static uint32_t stT = 0;

static int hits = 0, fails = 0;                             // fails : erreurs cumulées, élargit les repères (coup de pouce)
static float doorX = X_MIN;
static int doorDir = 1;
static bool doorVisible = false;
static uint32_t nextTurnAt = 0, lastUpdate = 0, pendingSpawnAt = 0, lockUntil = 0;
static uint32_t flashUntil = 0, fbUntil = 0, lastProgress = 0, burstUntil = 0;
static uint16_t flashCol = 0, fbCol = 0;
static char fbText[32] = "";
static int burstX = 160;
static bool easyMode = false;
static uint32_t statusUntil = 0, holdStart = 0, lastFrame = 0;

struct Confetti { float x, y, vx, vy; uint16_t c; };
static Confetti conf[30];

static const char* stateName() {
  switch (st) { case ST_OFF: return "attente"; case ST_WIN: return "victoire"; default: return "jeu"; }
}

static void publishState() { if (mqtt.connected()) mqtt.publish(tEtat, stateName(), true); }
static void publishEvent(const char* e) { if (mqtt.connected()) mqtt.publish(tEvt, e); }
static void publishEventN(const char* e, int n) { char b[24]; snprintf(b, sizeof b, "%s_%d", e, n); publishEvent(b); }

static void tryPublishVictory() {
  if (!pendingVictory || !mqtt.connected()) return;
  bool a = mqtt.publish(tEtat, "victoire", true);
  bool b = mqtt.publish(tPortailCmd, "victoire");          // non retenu : le portail ignore les messages retenus
  mqtt.publish(tEvt, "victoire");
  if (a && b) pendingVictory = false;
}

static void setState(State s) { st = s; stT = millis(); }

static void feedback(const char* t, uint16_t col, uint32_t ms = 800) {
  snprintf(fbText, sizeof fbText, "%s", t); fbCol = col; fbUntil = millis() + ms;
}
static void flash(uint16_t col, uint32_t ms = 260) { flashCol = col; flashUntil = millis() + ms; }

static int level() { return hits > 2 ? 2 : hits; }
static float tolerance() {                                  // repère élargi après des ratés, et en mode facile
  float m = 1.0f + 0.12f * (fails > 6 ? 6 : fails);
  if (easyMode) m *= 1.3f;
  return TOL[level()] * m;
}
static float decoyX() { return X_MIN + X_MAX - doorX; }     // le faux EXIT court en miroir
static bool hasDecoy() { return doorVisible && hits >= 2; }

static void scheduleTurn(uint32_t now) {
  int l = level();
  nextTurnAt = TURN_MAX[l] ? now + random(TURN_MIN[l], TURN_MAX[l]) : 0;
}

static void enterOff() {
  st = ST_OFF; stT = millis();
  hits = fails = 0; doorVisible = false; pendingVictory = false;
  clearNotes();
  M5.Display.setBrightness(0); M5.Display.fillScreen(C_BLACK);
  if (useSprite) canvas.fillScreen(C_BLACK);
  publishState();
}

static void startGame(const char* from) {
  if (st != ST_OFF) return;
  hits = fails = 0; doorVisible = false; pendingVictory = false;
  M5.Display.setBrightness(SCREEN_BRIGHTNESS);
  setState(ST_BOOT);
  sfxStart();
  publishState();
  char e[24]; snprintf(e, sizeof e, "start_%s", from); publishEvent(e);
}

static void spawnDoor() {                                   // la porte entre en courant par un bord de l'écran
  uint32_t now = millis();
  doorDir = random(2) ? 1 : -1;
  doorX = doorDir > 0 ? X_MIN : X_MAX;
  doorVisible = true; lastUpdate = now; scheduleTurn(now);
}

static void enterPlay() {
  setState(ST_PLAY);
  hits = fails = 0; lastProgress = millis(); fbUntil = flashUntil = burstUntil = 0;
  pendingSpawnAt = lockUntil = millis() + 500;               // courte pause avant la première porte
  doorVisible = false;
}

static void startWin() {
  setState(ST_WIN);
  doorVisible = false;
  for (auto& p : conf) { p.x = random(0, 320); p.y = random(-120, 0); p.vx = random(-30, 30); p.vy = random(60, 140); p.c = rgb(random(80, 255), random(80, 255), random(80, 255)); }
  sfxFanfare();
  pendingVictory = true; tryPublishVictory();
}

static void onHit(int slot) {
  hits++; lastProgress = millis();
  publishEventN("hit", hits);
  burstX = SLOT_X[slot]; burstUntil = millis() + CELEBRATE_MS;
  doorVisible = false; flash(C_GRN); sfxHit();
  if (hits >= NEEDED) { startWin(); return; }
  feedback(hits == 1 ? "1/3  BIEN JOUE !" : "2/3  ELLE ACCELERE !", C_GRN, CELEBRATE_MS);
  pendingSpawnAt = lockUntil = millis() + CELEBRATE_MS;
}

static void onMiss(int slot, bool decoy, bool tooEarly) {
  if (hits > 0) hits--;
  fails++;
  publishEvent(decoy ? "faux" : (tooEarly ? "rate_tot" : "rate_tard"));
  flash(C_RED, 360); sfxMiss();
  feedback(decoy ? "C'EST UN FAUX !" : (tooEarly ? "TROP TOT !" : "TROP TARD !"), C_RED, PENALTY_MS);
  lockUntil = millis() + PENALTY_MS;                         // la porte continue de courir pendant le blocage
  if (doorVisible) scheduleTurn(millis());
  (void)slot;
}

static void onPress(int slot) {
  uint32_t now = millis();
  if (st != ST_PLAY || !doorVisible || now < lockUntil) return;
  float tol = tolerance(), d = doorX - SLOT_X[slot];
  if (fabsf(d) <= tol) { onHit(slot); return; }
  bool decoy = hasDecoy() && fabsf(decoyX() - SLOT_X[slot]) <= tol;
  onMiss(slot, decoy, doorDir * d < 0);                      // la porte n'est pas encore arrivée dans le repère = trop tôt
}

static void updatePlay(uint32_t now) {
  if (!doorVisible) { if (now >= pendingSpawnAt) spawnDoor(); return; }
  float dt = (now - lastUpdate) / 1000.0f; if (dt > 0.05f) dt = 0.05f; lastUpdate = now;
  doorX += doorDir * SPEED[level()] * dt;
  if (doorX >= X_MAX) { doorX = X_MAX; doorDir = -1; }
  else if (doorX <= X_MIN) { doorX = X_MIN; doorDir = 1; }
  if (nextTurnAt && now >= nextTurnAt) { doorDir = -doorDir; scheduleTurn(now); }   // la porte change d'avis
}

// ---------------------------------------------------------------------
//  Commandes MQTT
// ---------------------------------------------------------------------
static void onMessage(char* topic, byte* payload, unsigned int len) {
  char msg[40]; if (len > sizeof(msg) - 1) len = sizeof(msg) - 1;
  for (unsigned i = 0; i < len; i++) msg[i] = (char)tolower(payload[i]);
  msg[len] = 0;
  while (len && (msg[len - 1] == ' ' || msg[len - 1] == '\n' || msg[len - 1] == '\r')) msg[--len] = 0;

  if (!strcmp(topic, tScan)) { if (!strcmp(msg, "masque_ok")) startGame("rfid"); return; }
  if (strcmp(topic, tCmd)) return;
  if (!strcmp(msg, "start"))        startGame("mqtt");
  else if (!strcmp(msg, "reset"))   enterOff();
  else if (!strcmp(msg, "gagner"))  { if (st == ST_OFF) startGame("mj"); if (st == ST_BOOT || st == ST_INTRO || st == ST_PLAY) startWin(); }
  else if (!strcmp(msg, "facile"))  easyMode = true;
  else if (!strcmp(msg, "normal"))  easyMode = false;
  else if (!strcmp(msg, "son_on"))  soundOn = true;
  else if (!strcmp(msg, "son_off")) soundOn = false;
}

// Diagnostic de connexion (affiché sur l'écran de statut : maintenir B 1,5 s écran éteint)
static int mqttTries = 0, lastTcp = -1, lastState = 99;
static const char* mqttStateTxt(int s) {
  switch (s) {
    case -4: return "delai depasse (pas de CONNACK)";
    case -3: return "connexion perdue";
    case -2: return "TCP impossible vers le broker";
    case -1: return "deconnecte";
    case 0:  return "OK";
    case 1: return "protocole refuse";
    case 2: return "identifiant refuse";
    case 3: return "broker indisponible";
    case 4: return "identifiants invalides";
    case 5: return "non autorise";
    default: return "pas encore essaye";
  }
}

static void ensureNetwork(uint32_t now) {
  static uint32_t lastWifi = 0, lastMqtt = 0;
  if (WiFi.status() != WL_CONNECTED) { if (now - lastWifi > 10000) { lastWifi = now; WiFi.reconnect(); } return; }
  if (mqtt.connected()) return;
  if (st == ST_PLAY && !pendingVictory) return;                       // pas de reconnexion bloquante en pleine partie
  if (now - lastMqtt < 5000) return;
  lastMqtt = now; mqttTries++;
  lastTcp = net.connect(MQTT_HOST, MQTT_PORT, 3000) ? 1 : 0;          // test TCP seul : « le Pi est injoignable » ou « le dialogue MQTT échoue » ?
  net.stop();
  if (!lastTcp) { lastState = -2; return; }
  char id[24]; snprintf(id, sizeof id, "m5-exit-%04X", (unsigned)(ESP.getEfuseMac() >> 32) & 0xFFFF);
  bool ok = (MQTT_USER[0])
    ? mqtt.connect(id, MQTT_USER, MQTT_PASSWORD, tEtat, 0, true, "hors_ligne")
    : mqtt.connect(id, tEtat, 0, true, "hors_ligne");
  lastState = mqtt.state();
  if (ok) { mqtt.subscribe(tCmd); mqtt.subscribe(tScan); publishState(); tryPublishVictory(); }
}

// ---------------------------------------------------------------------
//  Dessin
// ---------------------------------------------------------------------
static void drawDoor(int cx, int baseY, bool decoy, int leafW = 64, bool open = false) {
  const int w = 64, h = 96;
  uint16_t wood = decoy ? C_PURP : C_BROWN, woodD = decoy ? rgb(70, 20, 110) : C_BROWND;
  g->fillRect(cx - w / 2 - 4, baseY - h - 4, w + 8, h + 4, woodD);                  // cadre
  if (open) g->fillRect(cx - w / 2, baseY - h, w, h, C_CREAM);                       // lumière derrière
  g->fillRect(cx - w / 2, baseY - h, leafW, h, wood);                                // battant
  if (leafW > 20) {
    g->fillRect(cx - w / 2 + 6, baseY - h + 8, leafW / 2 - 8, 34, woodD);
    g->fillRect(cx - w / 2 + 6, baseY - h + 52, leafW / 2 - 8, 34, woodD);
    g->fillRect(cx - w / 2 + leafW / 2 + 2, baseY - h + 8, leafW / 2 - 8, 34, woodD);
    g->fillRect(cx - w / 2 + leafW / 2 + 2, baseY - h + 52, leafW / 2 - 8, 34, woodD);
    g->fillCircle(cx - w / 2 + leafW - 10, baseY - h / 2, 4, C_YEL);                 // poignée
  }
  uint16_t signBg = decoy ? C_DRED : C_DGRN, signFg = decoy ? C_ORANGE : C_GRN;      // le faux EXIT est rouge et écrit « EXLT »
  g->fillRoundRect(cx - 30, baseY - h - 28, 60, 22, 3, signBg);
  g->drawRoundRect(cx - 30, baseY - h - 28, 60, 22, 3, signFg);
  textC(decoy ? "EXLT" : "EXIT", cx, baseY - h - 17, &fonts::Font2, 1, signFg);
}

static void drawPads(int highlight) {
  for (int i = 0; i < 3; i++) {
    g->fillRoundRect(SLOT_X[i] - 30, 218, 60, 22, 6, i == highlight ? C_YEL : C_INK);
    char l[2] = {(char)('A' + i), 0};
    textC(l, SLOT_X[i], 229, &fonts::Font4, 1, i == highlight ? C_INK : C_YEL);
  }
}

static void drawBrackets(float tol) {                                                // repères au-dessus des boutons
  int t = (int)tol;
  for (int i = 0; i < 3; i++) {
    int x0 = SLOT_X[i] - t, x1 = SLOT_X[i] + t;
    g->fillRect(x0, 188, 2 * t + 1, 4, C_YEL);                                       // tapis lumineux au sol
    g->drawFastVLine(x0, 70, 118, C_DYEL); g->drawFastVLine(x1, 70, 118, C_DYEL);    // montants du repère
    g->drawFastHLine(x0, 70, 6, C_YEL); g->drawFastHLine(x1 - 5, 70, 6, C_YEL);
  }
}

static void drawStage(uint32_t now) {
  g->fillScreen(C_BG);
  for (int i = 0; i < 8; i++) g->fillRect(i * 40, 0, 40, 34, (i & 1) ? rgb(120, 110, 90) : rgb(130, 24, 30));   // toile de chapiteau
  g->fillRect(0, 34, 320, 3, C_INK);
  g->fillRect(0, 186, 320, 30, C_FLOOR);
  for (int i = 0; i < 3; i++) {                                                      // pastilles de progression
    int x = 130 + i * 30;
    if (i < hits) g->fillCircle(x, 17, 10, C_YEL); else { g->fillCircle(x, 17, 10, C_INK); g->drawCircle(x, 17, 10, C_YEL); }
  }
  drawBrackets(tolerance());
  drawPads(-1);
  if (doorVisible) {
    if (hasDecoy()) drawDoor((int)decoyX(), 186, true);
    drawDoor((int)doorX, 186, false);                                                // la vraie porte est dessinée par-dessus
  }
  if (now < burstUntil) {                                                            // étincelles de réussite
    float p = 1.0f - (burstUntil - now) / (float)CELEBRATE_MS;
    for (int i = 0; i < 10; i++) {
      float a = i * 0.628f; int r = 10 + (int)(p * 46);
      g->fillRect(burstX + (int)(cosf(a) * r), 150 + (int)(sinf(a) * r), 4, 4, (i & 1) ? C_YEL : C_WHITE);
    }
  }
  if (now < fbUntil) textC(fbText, 160, 49, &fonts::Font4, 1, fbCol);
  else if (now - lastProgress > 25000 && ((now / 800) & 1)) textC("APPUIE QUAND ELLE PASSE !", 160, 49, &fonts::Font2, 1, C_CREAM);
  if (now < flashUntil) for (int i = 0; i < 4; i++) g->drawRect(i, i, 320 - 2 * i, 240 - 2 * i, flashCol);
}

static void drawBoot(uint32_t now) {
  uint32_t t = now - stT;
  g->fillScreen(C_BLACK);
  const char* lines[4] = {"CONNEXION A CAINE.EXE...", "PORTE EXIT ........ DETECTEE", "STATUT ............ ELLE FUIT", "PREPARATION DU PIEGE..."};
  for (int i = 0; i < 4; i++) {
    uint32_t t0 = i * 380; if (t < t0) break;
    int n = (int)((t - t0) / 18); char b[40]; snprintf(b, sizeof b, "%.*s", n, lines[i]);
    textL(b, 10, 30 + i * 28, &fonts::Font2, 1, i == 2 ? C_RED : rgb(120, 255, 150));
  }
  for (int i = 0; i < 6; i++) g->fillRect(random(0, 320), random(0, 240), random(20, 120), 2, random(2) ? C_PINK : rgb(8, 217, 214));   // parasites
}

static void drawIntro(uint32_t now) {
  uint32_t t = now - stT;
  g->fillScreen(C_BG);
  textC("ATTRAPE LA PORTE !", 160, 15, &fonts::Font4, 1, C_YEL);
  textC("Appuie sur le bouton quand elle", 160, 38, &fonts::Font2, 1, C_CREAM);
  textC("passe dans le repere, juste au-dessus !", 160, 54, &fonts::Font2, 1, C_CREAM);
  g->fillRect(0, 186, 320, 30, C_FLOOR);
  drawBrackets(TOL[0]);
  float ph = fmodf(t / 1000.0f * 170.0f, 2 * (X_MAX - X_MIN));                        // démonstration : la porte court de gauche à droite
  float x = X_MIN + (ph < (X_MAX - X_MIN) ? ph : 2 * (X_MAX - X_MIN) - ph);
  drawDoor((int)x, 186, false);
  int hl = -1; for (int i = 0; i < 3; i++) if (fabsf(x - SLOT_X[i]) <= TOL[0]) hl = i;
  drawPads(hl);                                                                      // le bouton s'allume quand la porte est dedans
  textC("3 reussites - ne te trompe pas !", 160, 204, &fonts::Font2, 1, C_PINK);
}

static void drawFinal(uint32_t t) {                                                   // t = ms depuis la révélation : on renvoie les joueurs vers l'écran principal
  g->fillScreen(C_BG);
  for (int i = 0; i < 8; i++) g->fillRect(i * 40, 0, 40, 26, (i & 1) ? rgb(120, 110, 90) : rgb(130, 24, 30));   // toile de chapiteau
  textC("SORTIE TROUVEE !", 160, 52, &fonts::Font4, 1, C_GRN);
  textC("Plus qu'une formalite :", 160, 92, &fonts::Font2, 1, C_CREAM);
  textC("SCANNE LE QR CODE", 160, 124, &fonts::Font4, 1, C_YEL);
  textC("affiche sur l'ecran principal", 160, 156, &fonts::Font2, 1, C_CREAM);
  textC("avec ton telephone !", 160, 176, &fonts::Font2, 1, C_CREAM);
  textC("(fais-moi confiance... Caine)", 160, 212, &fonts::Font2, 1, (t / 700) & 1 ? C_PINK : C_PURP);
  int p = (int)((t / 120) % 8);                                                       // petits carres qui tournent autour du texte
  for (int i = 0; i < 8; i++) g->fillRect(40 + i * 34, 76, 6, 6, i == p ? C_YEL : C_DYEL);
}

static void drawWin(uint32_t now) {
  uint32_t t = now - stT;
  if (t >= WIN_REVEAL_MS) {
    uint32_t r = t - WIN_REVEAL_MS;
    if (r < 120) { g->fillScreen(C_BLACK); return; }                                  // « claquement » juste avant la révélation
    drawFinal(r); return;
  }
  if (t < 1200) {                                                                     // porte victorieuse + confettis
    g->fillScreen(C_BG);
    g->fillRect(0, 186, 320, 30, C_FLOOR);
    drawDoor(160, 186 + (int)(sinf(t / 90.0f) * 3), false);
    textC("BRAVO !", 160, 26, &fonts::Font4, 2, C_YEL);
  } else if (t < 2400) {                                                              // la porte s'ouvre
    float p = (t - 1200) / 1200.0f;
    g->fillScreen(rgb(255, (int)(120 + 124 * p), (int)(60 + 154 * p)));
    g->fillRect(0, 186, 320, 30, C_FLOOR);
    drawDoor(160, 186, false, 64 - (int)(p * 56), true);
    textC("ELLE S'OUVRE...", 160, 26, &fonts::Font4, 1, C_INK);
  } else {                                                                            // « retour au monde réel »
    float p = (t - 1200) / 4200.0f; if (p > 0.99f) p = 0.99f;
    g->fillScreen(C_CREAM);
    textC("RETOUR AU MONDE REEL", 160, 70, &fonts::Font4, 1, C_INK);
    textC("Deverrouillage de la simulation...", 160, 104, &fonts::Font2, 1, C_INK);
    g->drawRect(30, 130, 260, 28, C_INK);
    int w = (int)(p * 252); for (int x = 0; x < w; x += 14) g->fillRect(34 + x, 134, (x + 12 <= w) ? 12 : (w - x), 20, rgb(0, 0, 128));
    char b[8]; snprintf(b, sizeof b, "%d %%", (int)(p * 100)); textC(b, 160, 180, &fonts::Font4, 1, C_INK);
  }
  for (auto& c : conf) {                                                              // confettis (début de séquence)
    if (t < 2400) g->fillRect((int)c.x, (int)c.y, 5, 8, c.c);
    c.x += c.vx * 0.04f; c.y += c.vy * 0.04f; if (c.y > 240) { c.y = -10; c.x = random(0, 320); }
  }
}

static void drawStatus() {
  g->fillScreen(C_BLACK);
  char b[64];
  textL("PORTE EXIT - diagnostic", 8, 8, &fonts::Font2, 1, C_YEL);
  bool wifi = WiFi.status() == WL_CONNECTED;
  snprintf(b, sizeof b, "Wi-Fi : %s", wifi ? WiFi.localIP().toString().c_str() : "non connecte"); textL(b, 8, 30, &fonts::Font2, 1, C_WHITE);
  snprintf(b, sizeof b, "SSID  : \"%s\"  %d dBm", WIFI_SSID, wifi ? (int)WiFi.RSSI() : 0); textL(b, 8, 50, &fonts::Font2, 1, C_WHITE);
  snprintf(b, sizeof b, "Broker: %s:%d", MQTT_HOST, MQTT_PORT); textL(b, 8, 70, &fonts::Font2, 1, C_WHITE);
  snprintf(b, sizeof b, "TCP   : %s", lastTcp < 0 ? "pas encore essaye" : (lastTcp ? "ok" : "ECHEC (le Pi ne repond pas)")); textL(b, 8, 90, &fonts::Font2, 1, lastTcp == 0 ? C_RED : C_WHITE);
  snprintf(b, sizeof b, "MQTT  : %s", mqtt.connected() ? "connecte" : mqttStateTxt(lastState)); textL(b, 8, 110, &fonts::Font2, 1, mqtt.connected() ? C_GRN : C_WHITE);
  snprintf(b, sizeof b, "Code  : %d   essais : %d", lastState, mqttTries); textL(b, 8, 130, &fonts::Font2, 1, rgb(160, 160, 160));
  snprintf(b, sizeof b, "Etat  : %s   Son : %s", stateName(), soundOn ? "oui" : "non"); textL(b, 8, 150, &fonts::Font2, 1, C_WHITE);
  textL("A+C 2 s : test local", 8, 190, &fonts::Font2, 1, rgb(160, 160, 160));
}

// ---------------------------------------------------------------------
//  setup / loop
// ---------------------------------------------------------------------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Speaker.setVolume(SOUND_VOLUME);
  M5.Display.setBrightness(0);
  canvas.setColorDepth(8);                                  // 76 800 octets : passe sur un Core sans PSRAM
  useSprite = canvas.createSprite(M5.Display.width(), M5.Display.height()) != nullptr;
  g = useSprite ? (lgfx::LovyanGFX*)&canvas : (lgfx::LovyanGFX*)&M5.Display;
  randomSeed(esp_random());

  snprintf(tCmd, sizeof tCmd, "%s/m5/cmd", MQTT_PREFIX);
  snprintf(tScan, sizeof tScan, "%s/rfid/scan", MQTT_PREFIX);
  snprintf(tEtat, sizeof tEtat, "%s/m5/etat", MQTT_PREFIX);
  snprintf(tEvt, sizeof tEvt, "%s/m5/evenement", MQTT_PREFIX);
  snprintf(tPortailCmd, sizeof tPortailCmd, "%s/portail/cmd", MQTT_PREFIX);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                                     // l'économie d'énergie du Wi-Fi retarde les paquets et fait échouer MQTT sur certains réseaux
#if M5_STATIC_IP
  { IPAddress ip, gw, sn, dns; ip.fromString(M5_IP); gw.fromString(M5_GATEWAY); sn.fromString(M5_SUBNET); dns.fromString(M5_DNS); WiFi.config(ip, gw, sn, dns); }
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setSocketTimeout(5);
  mqtt.setKeepAlive(15);
  enterOff();
}

void loop() {
  M5.update();
  uint32_t now = millis();
  ensureNetwork(now);
  mqtt.loop();
  updateSound(now);
  if (pendingVictory && (now & 1023) < 20) tryPublishVictory();

  // --- boutons ---
  if (st == ST_OFF) {
#if LOCAL_TEST_START
    if (M5.BtnA.isPressed() && M5.BtnC.isPressed()) { if (!holdStart) holdStart = now; if (now - holdStart > 2000) { holdStart = 0; startGame("local"); } }
    else holdStart = 0;
#endif
    if (M5.BtnB.pressedFor(1500)) { statusUntil = now + 15000; M5.Display.setBrightness(120); }
  } else if (st == ST_INTRO) {
    if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || M5.BtnC.wasPressed()) enterPlay();
  } else if (st == ST_PLAY) {
    if (M5.BtnA.wasPressed()) onPress(0);
    if (M5.BtnB.wasPressed()) onPress(1);
    if (M5.BtnC.wasPressed()) onPress(2);
  }

  // --- logique ---
  if (st == ST_BOOT && now - stT > BOOT_MS) setState(ST_INTRO);
  else if (st == ST_INTRO && now - stT > INTRO_MS) enterPlay();
  else if (st == ST_PLAY) updatePlay(now);

  // --- affichage (~25 images/s) ---
  if (now - lastFrame < 40) return;
  lastFrame = now;
  if (st == ST_OFF) {
    if (statusUntil && now < statusUntil) { drawStatus(); if (useSprite) canvas.pushSprite(0, 0); }
    else if (statusUntil) { statusUntil = 0; M5.Display.setBrightness(0); M5.Display.fillScreen(C_BLACK); }
    return;
  }
  switch (st) {
    case ST_BOOT:  drawBoot(now);  break;
    case ST_INTRO: drawIntro(now); break;
    case ST_PLAY:  drawStage(now); break;
    case ST_WIN:   drawWin(now);   break;
    default: break;
  }
  if (useSprite) canvas.pushSprite(0, 0);
}
