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
LED FlecheEST(7);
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

//BOUTON MoniteurConflit(35);
//BOUTON ContactUrgence(36);

LED LedPietonSUD(0);
LED LedPietonEST(45);
LED LedPietonNORD(48);
LED LedPietonOUEST(16);
LED RougeOUEST(47);
LED JauneOUEST(21);
LED VertOUEST(20);
LED FlecheOUEST(19);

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

    
    // Création des tâches
    xTaskCreate(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskPieton, "Pieton", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskRedmode, "Reset", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskEmergencyCar, "EmergencyCar", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskEmegencyStop, "StopUrgence", 2048, nullptr, 1, nullptr);
}

void loop() {
    
}
