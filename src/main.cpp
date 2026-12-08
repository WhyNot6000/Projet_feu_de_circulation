#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "LED/led.h"
#include "Bouton/bouton.h"

constexpr uint32_t SUD_NORD_GREEN_SECONDS = 15;
constexpr uint32_t EST_OUEST_GREEN_SECONDS = 15;
constexpr uint32_t YELLOW_SECONDS = 3;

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

//Led pour les fleches
const int Pin_FlecheEST = 7;   
const int Pin_FlecheOUEST = 19;

LED ledEST(Pin_FlecheEST);
LED ledOUEST(Pin_FlecheOUEST);

BOUTON PietonSUD(42);
BOUTON PietonEST(41);
BOUTON PietonNORD(40);
BOUTON PietonOUEST(39);
BOUTON VoitureSUD(38);
BOUTON VoitureEST(37);
BOUTON VoitureNORD(36);
BOUTON VoitureOUEST(35);

//BOUTON MoniteurConflit(35);
//BOUTON ContactUrgence(36);

LED LedPietonSUD(0);
LED LedPietonEST(45);
LED LedPietonNORD(48);
LED LedPietonOUEST(16);
LED RougeOUEST(47);
LED JauneOUEST(21);
LED VertOUEST(20);

bool FlecheEST_State = false;
bool FlecheOUEST_State = false;

// ===============================
// Configuration WiFi
// ===============================
const char* ssid = "TGE-IOT";
const char* password = "iOTN3t$$";

// Serveur Web sur le port 80
WebServer server(80);

// ===============================
// Page principale
// ===============================
void handleRoot()
{
  File file = LittleFS.open("/index.html", "r");

  if (!file)
  {
    server.send(500, "text/plain", "Erreur : index.html introuvable");
    return;
  }

  server.streamFile(file, "text/html");
  file.close();
}


void handleCSS()
{
  File file = LittleFS.open("/style.css", "r");

  if (!file)
  {
    server.send(404, "text/plain", "Erreur : style.css introuvable");
    return;
  }

  server.streamFile(file, "text/css");
  file.close();
}

void handleJS()
{
  File file = LittleFS.open("/script.js", "r");

  if (!file)
  {
    server.send(404, "text/plain", "Erreur : script.js introuvable");
    return;
  }

  server.streamFile(file, "text/javascript");
  file.close();
}

void handleLedState()
{
  //Creation du document JSON
  JsonDocument doc;

  //Lire l'état de la DEL
  FlecheEST_State = digitalRead(Pin_FlecheEST);

  //Lire l'état de la DEL
  FlecheOUEST_State = digitalRead(Pin_FlecheOUEST);
  
  //
  doc["ledEST"] = FlecheEST_State?"Vert":"Rouge";//"Jaune";
  doc["ledOUEST"] = FlecheOUEST_State?"Vert":"Rouge";//:"Jaune";

  //Chaine pour stocker le document JSON
  String data;

  //
  serializeJson(doc,data);

  //
  server.send(200, "application/json", data);
}

void handleLedControl_EST()
{
  //Recevoire des données de la page web
  JsonDocument doc;

  //Verifier si la requete contient des donnees JSON
  if(!server.hasArg("plain")){
  }
  
  //Desserialiser les données JSON reçue
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  //Si erreure de deserialisation, envoyer un message d'erreur
  if(error){
    server.send(400,"application/json","{\"error\":\"Aucune donnée JSON reçue\"}");
    return;
  }

  //Mettre a jour l'état de la DEL
  FlecheEST_State = doc["ledEST"];
  //Modifier l'état physique de la DEL
  if(FlecheEST_State){
    ledEST.allumer();
  }else{
    ledEST.eteindre();
  }

  //Renvoyer une réponse à l'utilisateur (web)
  JsonDocument response;
  response["led"] = FlecheEST_State? "Vert":"Rouge";//:"Jaune"

  //Serialization de la réponse JSON
  String data;
  serializeJson(response, data);

  //Envoi de la réponse JSON
  server.send(200,"application/json",data);

}

void handleLedControl_OUEST()
{
  //Recevoire des données de la page web
  JsonDocument doc;

  //Verifier si la requete contient des donnees JSON
  if(!server.hasArg("plain")){
  }
  
  //Desserialiser les données JSON reçue
  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  
  //Si erreure de deserialisation, envoyer un message d'erreur
  if(error){
    server.send(400,"application/json","{\"error\":\"Aucune donnée JSON reçue\"}");
    return;
  }

  //Mettre a jour l'état de la DEL
  FlecheOUEST_State = doc["ledOUEST"];
  //Modifier l'état physique de la DEL
  if(FlecheOUEST_State){
    ledOUEST.allumer();
  }else{
    ledOUEST.eteindre();
  }

  //Renvoyer une réponse à l'utilisateur (web)
  JsonDocument response;
  response["ledOUEST"] = FlecheOUEST_State? "Vert":"Rouge";

  //Serialization de la réponse JSON
  String data;
  serializeJson(response, data);

  //Envoi de la réponse JSON
  server.send(200,"application/json",data);

}

enum class SignalState {
    Red,
    Yellow,
    Green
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
    }
}

void setSudNord(SignalState state) {
    setSignal(RougeSUD_NORD, JauneSUD_NORD, VertSUD_NORD, state);
}

void setEstOuest(SignalState state) {
    setSignal(RougeEST, JauneEST, VertEST, state);
    setSignal(RougeOUEST, JauneOUEST, VertOUEST, state);
}

void vtaskTrafficCycle(void*) {
    FlecheEST.eteindre();
    FlecheOUEST.eteindre();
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

void vtaskPieton(void*) {
    while (true) {
        if (1 == PietonSUD.LECTURE()) {
            LedPietonSUD.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonSUD.eteindre();
        }
        if (1 == PietonEST.LECTURE()) {
            LedPietonEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonEST.eteindre();
        }
        if (1 == PietonNORD.LECTURE()) {
            LedPietonNORD.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonNORD.eteindre();
        }
        if (1 == PietonOUEST.LECTURE()) {
            LedPietonOUEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonOUEST.eteindre();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskEmergencyCar(void*){
    while(1){
        //if(){
            setEstOuest(SignalState::Red);
            setSudNord(SignalState::Red);
        //}

        vTaskDelay(pdMS_TO_TICKS(500));
        if (1 == PietonEST.LECTURE()) {
            LedPietonEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonEST.eteindre();
        }
        if (1 == PietonNORD.LECTURE()) {
            LedPietonNORD.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonNORD.eteindre();
        }
        if (1 == PietonOUEST.LECTURE()) {
            LedPietonOUEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(5000));
            LedPietonOUEST.eteindre();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskEmegencyStop(void*){
    while(1){
        
        //if(ContactUrgence == HIGH){
            //red.eteindre();
            //yellow.eteindre();
            //green.eteindre();
        //}

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void vtaskRedmode(void*){ // Tache de reset
    while(1){
        // Attendre une notification et compteur remis à 0
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        for(;;){
            setEstOuest(SignalState::Red);
            setSudNord(SignalState::Red);
            vTaskDelay(pdMS_TO_TICKS(250));
            //red.eteindre();
            vTaskDelay(pdMS_TO_TICKS(250));
        }
    }
}

void setup() {
    // L'initialisation du port serial
    Serial.begin(115200);
    delay(1000);

    // L'initialisation des composantes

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
    server.on("/script.js", handleJS);

    server.on("/ledEst-control", HTTP_POST, handleLedControl_EST);
    server.on("/ledOuest-control", HTTP_POST, handleLedControl_OUEST);

    // Démarrage du serveur
    server.begin();

    Serial.println("Serveur Web démarré.");
    Serial.println("================================");

    // Création des tâches
    xTaskCreate(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskPieton, "Pieton", 2048, nullptr, 1, nullptr);
    //xTaskCreate(vtaskAllGreen, "ToutVert", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskRedmode, "Reset", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskEmergencyCar, "EmergencyCar", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskEmegencyStop, "StopUrgence", 2048, nullptr, 1, nullptr);
}

void loop() {
    server.handleClient();
}
