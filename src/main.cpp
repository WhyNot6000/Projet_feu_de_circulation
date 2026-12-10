#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "LED/led.h"
#include "Bouton/bouton.h"
#include "bouton/boutonPullup.h"
#include "Buzzer/buzzer.h"

// Temps pour les tâches : Marek
constexpr uint32_t SUD_NORD_GREEN_SECONDS = 15;
constexpr uint32_t EST_OUEST_GREEN_SECONDS = 15;
constexpr uint32_t YELLOW_SECONDS = 3;
constexpr uint32_t PEDESTRIAN_WALK_MS = 10000;

// Notification bitmask for pedestrian requests : Marek
constexpr uint32_t PED_SUD_NORD  = (1UL << 0);
constexpr uint32_t PED_EST_OUEST = (1UL << 1);

//Handeler : Marek
TaskHandle_t trafficCycleTaskHandle = nullptr;
TaskHandle_t redModeTaskHandle = nullptr;

// Forward declaration before use in vtaskAllGreen : Marek
void vtaskRedmode(void*);

//Initialisation des boutons et des dels : Marek
LED RougeEST(4);
LED JauneEST(5);
LED VertEST(6);
LED RougeSUD_NORD(15);
LED JauneSUD_NORD(1);
LED VertSUD_NORD(2);

BOUTON PietonSUD(42);
BOUTON PietonEST(41);
BOUTON PietonNORD(40);
BOUTON PietonOUEST(39);
BOUTON VoitureSUD(38);
BOUTON VoitureEST(37);
BOUTON VoitureNORD(36);
BOUTON VoitureOUEST(35);

LED LedPietonSUD(0);
LED LedPietonEST(45);
LED LedPietonNORD(48);
LED LedPietonOUEST(16);
LED RougeOUEST(47);
LED JauneOUEST(21);
LED VertOUEST(20);

//Led pour les fleches : Hugo
const int Pin_FlecheEST = 7;   
const int Pin_FlecheOUEST = 19;

LED FlecheEst(Pin_FlecheEST);
LED FlecheOuest(Pin_FlecheEST);

bool FlecheEST_State = false;
bool FlecheOUEST_State = false;

//Bruit sonor pour le personne avec une mauvaise vue : Hugo
const int BUZZER_PIN = 17;

//Création de l'objet : Hugo
Buzzer buzzer(BUZZER_PIN);

//Bouton d'urgence : Hugo
BOUTONPullup GreenMode(12);  //Vert
BOUTONPullup ContactUrgence(11);  //Blanc
BOUTONPullup EmergencyStop(10); //Blue

//Initialisation de bouton en état fermer : Hugo
bool GreenMode = false;
bool ContactUrgence = false;
bool EmergencyStop = false;

// ===============================
// Configuration WiFi : Hugo
// ===============================
const char* ssid = "TGE-IOT";
const char* password = "iOTN3t$$";

// Serveur Web sur le port 80
WebServer server(80);

// ===============================
// Page principale : Hugo
// ===============================

//Coeur 0
void handleRoot() {// Hugo
  File file = LittleFS.open("/index.html", "r");

  if (!file)
  {
    server.send(500, "text/plain", "Erreur : index.html introuvable");
    return;
  }

  server.streamFile(file, "text/html");
  file.close();
}

void handleCSS() {// Hugo
  File file = LittleFS.open("/style.css", "r");

  if (!file)
  {
    server.send(404, "text/plain", "Erreur : style.css introuvable");
    return;
  }

  server.streamFile(file, "text/css");
  file.close();
}

void handleJS() {// Hugo
  File file = LittleFS.open("/script.js", "r");

  if (!file)
  {
    server.send(404, "text/plain", "Erreur : script.js introuvable");
    return;
  }

  server.streamFile(file, "text/javascript");
  file.close();
}

//Etat des dels
void vtaskhandleLedState(void*) {// Hugo
  //Creation du document JSON
  JsonDocument doc;

  //Lire l'état de la DEL
  FlecheEST_State = digitalRead(Pin_FlecheEST);

  //Lire l'état de la DEL
  FlecheOUEST_State = digitalRead(Pin_FlecheOUEST);
  
  //Information dans les documents
  doc["ledEST"] = FlecheEST_State?"Vert":"Rouge";
  doc["ledOUEST"] = FlecheOUEST_State?"Vert":"Rouge";

  //Chaine pour stocker le document JSON
  String data;
  serializeJson(doc,data);
  server.send(200, "application/json", data);
}

// ===============================
// Système Circulation : Marek
// ===============================

//Coeur 1
enum class SignalState { // Marek
    Red,
    Yellow,
    Green,
    Blink
};

void setSignal(LED& red, LED& yellow, LED& green, SignalState state) {
    red.eteindre();
    yellow.eteindre();
    green.eteindre();

    switch (state) {
        case SignalState::Red:
            red.allumer();
            break;
        case SignalState::Yellow:
            yellow.allumer();
            break;
        case SignalState::Green:
            green.allumer();
            break;
        case SignalState::Blink:
            red.eteindre();
            yellow.eteindre();
            green.eteindre();
            break;
    }
}

void setSudNord(SignalState state) { // Sud et Nord sont connectées : Marek
    setSignal(RougeSUD_NORD, JauneSUD_NORD, VertSUD_NORD, state);
}

void setEstOuest(SignalState state) { // Marek
    setSignal(RougeEST, JauneEST, VertEST, state);
    setSignal(RougeOUEST, JauneOUEST, VertOUEST, state);
}

void setPedestriansSudNord(bool active) {// Marek
    if (active) {
        LedPietonSUD.allumer();
        LedPietonNORD.allumer();
    } else {
        LedPietonSUD.eteindre();
        LedPietonNORD.eteindre();
    }
}

void setPedestriansEstOuest(bool active) {// Marek
    if (active) {
        LedPietonEST.allumer();
        LedPietonOUEST.allumer();
    } else {
        LedPietonEST.eteindre();
        LedPietonOUEST.eteindre();
    }
}

void vtaskTrafficCycle(void*) {
    FlecheEST.eteindre();
    FlecheOUEST.eteindre();
    setPedestriansSudNord(false);
    setPedestriansEstOuest(false);
    setSudNord(SignalState::Red);
    setEstOuest(SignalState::Red);

    uint32_t notifiedBits = 0;

    esp_task_wdt_add(NULL); // Watchdog

    while (true) {
        // Phase 1: Sud/Nord Green, Est/Ouest Red -> Est/Ouest pedestrians can be active
        setSudNord(SignalState::Green);
        setEstOuest(SignalState::Red);
        setPedestriansSudNord(false);

        if (xTaskNotifyWait(0, PED_EST_OUEST, &notifiedBits, 0) == pdTRUE &&
            (notifiedBits & PED_EST_OUEST) != 0) {
            setPedestriansEstOuest(true);
            vTaskDelay(pdMS_TO_TICKS(PEDESTRIAN_WALK_MS));
            setPedestriansEstOuest(false);
        }

        vTaskDelay(pdMS_TO_TICKS(SUD_NORD_GREEN_SECONDS * 1000));

        // Sud/Nord Yellow -> turn off any active pedestrian lights
        setPedestriansSudNord(false);
        setPedestriansEstOuest(false);
        setSudNord(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));

        // Phase 2: Est/Ouest Green, Sud/Nord Red -> Sud/Nord pedestrians can be active
        setSudNord(SignalState::Red);
        setEstOuest(SignalState::Green);
        setPedestriansEstOuest(false);

        if (xTaskNotifyWait(0, PED_SUD_NORD, &notifiedBits, 0) == pdTRUE &&
            (notifiedBits & PED_SUD_NORD) != 0) {
            setPedestriansSudNord(true);
            vTaskDelay(pdMS_TO_TICKS(PEDESTRIAN_WALK_MS));
            setPedestriansSudNord(false);
        }

        vTaskDelay(pdMS_TO_TICKS(EST_OUEST_GREEN_SECONDS * 1000));

        // Est/Ouest Yellow -> turn off any active pedestrian lights
        setPedestriansSudNord(false);
        setPedestriansEstOuest(false);
        setEstOuest(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));

        setEstOuest(SignalState::Red);
    }
}

void vtaskPieton(void*) {// Marek
    while (true) {
        if (trafficCycleTaskHandle != nullptr) {
            if (PietonSUD.LECTURE() == 1 || PietonNORD.LECTURE() == 1) {
                xTaskNotify(trafficCycleTaskHandle, PED_SUD_NORD, eSetBits);
            }
            if (PietonEST.LECTURE() == 1 || PietonOUEST.LECTURE() == 1) {
                xTaskNotify(trafficCycleTaskHandle, PED_EST_OUEST, eSetBits);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskEmergencyCar(void*){// Hugo
    while(1){
        if(1 == ContactUrgence.LECTURE()){
            setEstOuest(SignalState::Red);
            setSudNord(SignalState::Red);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskEmegencyStop(void*) {// Hugo
    while (1) {
        if(1 == EmergencyStop.LECTURE()){
            setEstOuest(SignalState::Blink);
            setSudNord(SignalState::Blink);
            LedPietonEST.eteindre();
            LedPietonNORD.eteindre();
            LedPietonOUEST.eteindre();
            LedPietonSUD.eteindre();
            //Fermer Led fleche
            vTaskDelay(pdMS_TO_TICKS(5000));
        }
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void vtaskAllGreen(void*){// Hugo
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if(1 == GreenMode.appuye() && redModeTaskHandle != nullptr){
        setEstOuest(SignalState::Green);
        setSudNord(SignalState::Green);
        vTaskDelay(pdMS_TO_TICKS(1000));
        xTaskNotifyGive(redModeTaskHandle);
    }
    vTaskDelay(pdMS_TO_TICKS(500));
}

void vtaskRedmode(void*){ // Hugo
    // Attendre une notification et compteur remis à 0
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    for(int i = 0; i < 3; i++){
        setEstOuest(SignalState::Red);
        setSudNord(SignalState::Red);
        vTaskDelay(pdMS_TO_TICKS(250));
        setEstOuest(SignalState::Blink);
        setSudNord(SignalState::Blink);
        vTaskDelay(pdMS_TO_TICKS(250));
    }
    vTaskDelay(pdMS_TO_TICKS(250));
    xTaskNotifyGive(trafficCycleTaskHandle);
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    buzzer.init();
    EmergencyStop.begin();
    ContactUrgence.begin();
    GreenMode.begin();

    // L'état de base des composants
    buzzer.off();

    // ===============================
    // Initialisation de LittleFS
    // ===============================
    if (!LittleFS.begin(true))
    {
        Serial.println("Erreur lors du montage de LittleFS !");
        return;
    }

    Serial.println("LittleFS monté avec succès.");

    // ===============================
    // Connexion au WiFi
    // ===============================
    Serial.print("Connexion au WiFi : ");
    Serial.println(ssid);

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED)
    {
    delay(500);
    Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi connecté !");
    Serial.print("Adresse IP : ");
    Serial.println(WiFi.localIP());

    // ===============================
    // Routes du serveur Web
    // ===============================
    server.on("/", handleRoot);
    server.on("/style.css", handleCSS);

    // Démarrage du serveur
    server.begin();

    Serial.println("Serveur Web démarré.");
    Serial.println("================================");

    //Initialisation du Watchdog : Hugo
    esp_task_wdt_init(20, true); // Temps maximal autorisé sans information pour redémarrer le système /En ce moment il est a 20 seconde

    // Création des tâches : Hugo
    xTaskCreatePinnedToCore(vtaskhandleLedState, "LedState", 2048, nullptr, 1, nullptr,0);
    xTaskCreatePinnedToCore(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, &trafficCycleTaskHandle,1);
    xTaskCreatePinnedToCore(vtaskPieton, "Pieton", 2048, nullptr, 1, nullptr,1);
    xTaskCreatePinnedToCore(vtaskEmergencyCar, "EmergencyCar", 2048, nullptr, 2, nullptr,1);
    xTaskCreatePinnedToCore(vtaskEmegencyStop, "StopUrgence", 2048, nullptr, 2, nullptr,1);
    xTaskCreatePinnedToCore(vtaskRedmode, "Reset", 2048, nullptr, 2, nullptr,1);
    xTaskCreatePinnedToCore(vtaskAllGreen, "ToutVert", 2048, nullptr, 2, &redModeTaskHandle,1);
}

void loop() {
    server.handleClient();
}
