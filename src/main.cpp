#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "LED/led.h"
#include "Bouton/bouton.h"

constexpr uint32_t SUD_NORD_GREEN_SECONDS = 20;
constexpr uint32_t EST_OUEST_GREEN_SECONDS = 10;
constexpr uint32_t YELLOW_SECONDS = 1;

LED RougeEST(18);
LED JauneEST(19);
LED VertEST(20);
LED FlecheEST(21);
LED RougeSUD_NORD(22);
LED JauneSUD_NORD(23);
LED VertSUD_NORD(24);

BOUTON PietonSUD(7);
BOUTON PietonEST(6);
BOUTON PietonNORD(5);
BOUTON PietonOUEST(4);
BOUTON VoitureSUD(3);
BOUTON VoitureEST(2);
BOUTON VoitureNORD(1);
BOUTON VoitureOUEST(0);

BOUTON MoniteurConflit(35);
BOUTON ContactUrgence(36);

LED LedPietonSUD(17);
LED LedPietonEST(16);
LED LedPietonNORD(15);
LED LedPietonOUEST(14);
LED RougeOUEST(13);
LED JauneOUEST(12);
LED VertOUEST(11);
LED FlecheOUEST(10);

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

void setSudNord(SignalState state) { // Sud et Nord sont connectées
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

    for (;;) {
        setSudNord(SignalState::Green);
        setEstOuest(SignalState::Red);
        vTaskDelay(pdMS_TO_TICKS(SUD_NORD_GREEN_SECONDS * 1000));

        setSudNord(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));

        setSudNord(SignalState::Red);
        setEstOuest(SignalState::Green);
        vTaskDelay(pdMS_TO_TICKS(EST_OUEST_GREEN_SECONDS * 1000));

        setEstOuest(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));

        setEstOuest(SignalState::Red);
    }
}

void vtaskAllGreen(void*){
    while(1){
        //if(){
            //xTaskNotifyGive(MoniteurConflit);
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

//Fonction supplémentaires
// Repartir les dans dans les deux coeurs du micro

void vtaskEmergencyCar(void*){
    while(1){
        //if(){
            setEstOuest(SignalState::Red);
            setSudNord(SignalState::Red);
        //}

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}


// Idée supplémentaires
// Wizard : Faire une minutrie pour indiquer au piéton le temps qui reste
// WhyNot : Faire un panneau d'avertissement

void setup() {
    // L'initialisation du port serial
    Serial.begin(115200);
    delay(1000);

    // L'initialisation des composantes

    
    // Création des tâches
    xTaskCreate(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskAllGreen, "ToutVert", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskRedmode, "Reset", 2048, nullptr, 1, nullptr);
    xTaskCreate(vtaskEmegencyStop, "StopUrgence", 2048, nullptr, 1, nullptr);
}

void loop() {

}
