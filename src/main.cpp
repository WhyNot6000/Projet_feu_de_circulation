#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "LED/led.h"
#include "Bouton/bouton.h"
#include "buzzer/Buzzer.h"

// Marek
constexpr uint32_t SUD_NORD_GREEN_SECONDS = 15;
constexpr uint32_t EST_OUEST_GREEN_SECONDS = 15;
constexpr uint32_t YELLOW_SECONDS = 3;
constexpr uint32_t PEDESTRIAN_WALK_MS = 10000;

// Notification bitmask for pedestrian requests : Marek
constexpr uint32_t PED_SUD_NORD  = (1UL << 0);
constexpr uint32_t PED_EST_OUEST = (1UL << 1);

//Handeler : Marek
TaskHandle_t trafficCycleTaskHandle = nullptr;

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

LED ledEST(Pin_FlecheEST);
LED ledOUEST(Pin_FlecheOUEST);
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

bool FlecheEST_State = false;
bool FlecheOUEST_State = false;

//Bruit sonor pour le personne avec une mauvaise vue : Hugo
const int BUZZER_PIN = 17;

//Création de l'objet : Hugo
Buzzer buzzer(BUZZER_PIN);

//Bouton d'urgence : Hugo
BOUTON MoniteurConflit(10);  //Blue
BOUTON ContactUrgence(11);  //Blanc
BOUTON EmergencyStop(12); //Vert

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

void setSignal(LED& red, LED& yellow, LED& green, SignalState state) { // Marek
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

void vtaskTrafficCycle(void*) {// Marek
    ledEST.eteindre();
    ledOUEST.eteindre();
    setSudNord(SignalState::Red);
    setEstOuest(SignalState::Red);

    while (true) {
        setSudNord(SignalState::Green);
        setEstOuest(SignalState::Red);
         if (PietonEST.LECTURE() == 1) {
            LedPietonEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonEST.eteindre();
        }
        vTaskDelay(pdMS_TO_TICKS(SUD_NORD_GREEN_SECONDS * 1000));

        setSudNord(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));
        

        setSudNord(SignalState::Red);
        setEstOuest(SignalState::Green);
         if (PietonOUEST.LECTURE() == 1) {
            LedPietonOUEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonOUEST.eteindre();
        }
        vTaskDelay(pdMS_TO_TICKS(EST_OUEST_GREEN_SECONDS * 1000));

        setEstOuest(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));

        setEstOuest(SignalState::Red);
    }
}

void vtaskPieton(void*) {// Marek
    while (true) {
        if (1 == PietonSUD.LECTURE()) {
            LedPietonSUD.allumer();
            buzzer.on();
            vTaskDelay(pdMs_TO_TICKS(1000));
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonSUD.eteindre();
            buzzer.off():
        }
        if (1 == PietonEST.LECTURE()) {
            LedPietonEST.allumer();
            buzzer.on();
            vTaskDelay(pdMs_TO_TICKS(1000));
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonEST.eteindre();
            buzzer.off():
        }
        if (1 == PietonNORD.LECTURE()) {
            LedPietonNORD.allumer();
            buzzer.on();
            vTaskDelay(pdMs_TO_TICKS(1000));
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonNORD.eteindre();
            buzzer.off():
        }
        if (1 == PietonOUEST.LECTURE()) {
            LedPietonOUEST.allumer();
            buzzer.on();
            vTaskDelay(pdMs_TO_TICKS(1000));
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonOUEST.eteindre();
            buzzer.off():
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
    while(1){
        if(1 == MoniteurConflit.LECTURE()){
            xTaskNotifyGive(vtaskRedmode);
            }
        vTaskDelay(pdMS_TO_TICKS(500));
    }

}

void vtaskRedmode(void*){ // Hugo
    while(1){
        // Attendre une notification et compteur remis à 0
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        for(;;){
            setEstOuest(SignalState::Red);
            setSudNord(SignalState::Red);
            vTaskDelay(pdMS_TO_TICKS(250));
            setEstOuest(SignalState::Blink);
            setSudNord(SignalState::Blink);
            vTaskDelay(pdMS_TO_TICKS(250));
        }
    }
}

void setup() {
    // L'initialisation du port serial
    Serial.begin(115200);
    delay(1000);

    // L'initialisation des composantes
    buzzer.init();

    buzzer.off():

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

    // Création des tâches
    xTaskCreatePinnedToCore(vtaskhandleLedState, "LedState", 2048, nullptr, 1, nullptr,0);
    xTaskCreatePinnedToCore(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, &trafficCycleTaskHandle,1);
    xTaskCreatePinnedToCore(vtaskPieton, "Pieton", 2048, nullptr, 1, nullptr,1);
    xTaskCreatePinnedToCore(vtaskEmergencyCar, "EmergencyCar", 2048, nullptr, 2, nullptr,1);
    xTaskCreatePinnedToCore(vtaskEmegencyStop, "StopUrgence", 2048, nullptr, 2, nullptr,1);
    xTaskCreatePinnedToCore(vtaskRedmode, "Reset", 2048, nullptr, 2, nullptr,1);
    xTaskCreatePinnedToCore(vtaskAllGreen, "ToutVert", 2048, nullptr, 2, nullptr,1);
}

void loop() {
    server.handleClient();
}
