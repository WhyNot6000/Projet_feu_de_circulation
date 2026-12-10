#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "LED/led.h"
#include "Bouton/bouton.h"
#include "Bouton/boutonPullup.h"
#include "Buzzer/buzzer.h"

constexpr uint32_t SUD_NORD_GREEN_SECONDS = 15;
constexpr uint32_t EST_OUEST_GREEN_SECONDS = 15;
constexpr uint32_t YELLOW_SECONDS = 3;
constexpr uint32_t PEDESTRIAN_WALK_MS = 10000;

// Notification bitmask for pedestrian requests
constexpr uint32_t PED_SUD_NORD  = (1UL << 0);
constexpr uint32_t PED_EST_OUEST = (1UL << 1);
constexpr uint32_t FLECHE_EST = (1UL << 0);

TaskHandle_t trafficCycleTaskHandle = nullptr;
TaskHandle_t redModeTaskHandle = nullptr;
TaskHandle_t flecheTaskHandle = nullptr;

int Decalage = 0;

// Forward declaration before use in vtaskAllGreen
void vtaskRedmode(void*);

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

int priorite = 0;

LED FlecheEst(Pin_FlecheEST);
LED FlecheOuest(Pin_FlecheOUEST);

volatile bool FlecheEST_State = false;
bool FlecheOUEST_State = false;

//Bruit sonor pour le personne avec une mauvaise vue : Hugo
const int BUZZER_PIN = 17;

//Création de l'objet : Hugo
Buzzer buzzer(BUZZER_PIN);

//Bouton d'urgence : Hugo
BOUTONPullup GreenMode(12);  //Vert
BOUTONPullup ContactUrgence(11);  //Blanc
BOUTONPullup EmergencyStop(10); //Blue

// ===============================
// Système Circulation : Marek
// ===============================

//Coeur 1
enum class SignalState {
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

void setSudNord(SignalState state) {
    setSignal(RougeSUD_NORD, JauneSUD_NORD, VertSUD_NORD, state);
}

void setEstOuest(SignalState state) {
    setSignal(RougeEST, JauneEST, VertEST, state);
    setSignal(RougeOUEST, JauneOUEST, VertOUEST, state);
}

void setPedestriansSudNord(bool active) {
    if (active) {
        LedPietonSUD.allumer();
        LedPietonNORD.allumer();
        vTaskDelay(pdMS_TO_TICKS(8000));
        for (int i = 0; i < 10; i++) {
            LedPietonSUD.eteindre();
            LedPietonNORD.eteindre();
            vTaskDelay(pdMS_TO_TICKS(200));
            LedPietonSUD.allumer();
            LedPietonNORD.allumer();
            vTaskDelay(pdMS_TO_TICKS(200));
            LedPietonSUD.eteindre();
            LedPietonNORD.eteindre();
        }
    } else {
        LedPietonSUD.eteindre();
        LedPietonNORD.eteindre();
    }
}

void setPedestriansEstOuest(bool active) {
    if (active) {
        LedPietonEST.allumer();
        LedPietonOUEST.allumer();
        vTaskDelay(pdMS_TO_TICKS(8000));
         for (int i = 0; i < 10; i++) {
            LedPietonEST.eteindre();
            LedPietonOUEST.eteindre();
            vTaskDelay(pdMS_TO_TICKS(200));
            LedPietonEST.allumer();
            LedPietonOUEST.allumer();
            vTaskDelay(pdMS_TO_TICKS(200));
            LedPietonEST.eteindre();
            LedPietonOUEST.eteindre();   
        }
        
    } else {
        LedPietonEST.eteindre();
        LedPietonOUEST.eteindre();
    }
}

void vtaskTrafficCycle(void*) {
    FlecheEst.eteindre();
    FlecheOuest.eteindre();
    setPedestriansSudNord(false);
    setPedestriansEstOuest(false);
    setSudNord(SignalState::Red);
    setEstOuest(SignalState::Red);


    uint32_t notifiedBits = 0;

    while (true) {

        setSudNord(SignalState::Red);
        setEstOuest(SignalState::Red);
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (FlecheEST_State == true) {
            FlecheEst.allumer();
            FlecheOuest.allumer();
            vTaskDelay(pdMS_TO_TICKS(10000));
            FlecheEst.eteindre();
            FlecheOuest.eteindre();
            if (flecheTaskHandle != nullptr) {
                xTaskNotify(flecheTaskHandle, FLECHE_EST, eSetBits);
            }
        }
        setSudNord(SignalState::Green);
        setPedestriansSudNord(false);

        if (xTaskNotifyWait(0, PED_EST_OUEST, &notifiedBits, 0) == pdTRUE &&
            (notifiedBits & PED_EST_OUEST) != 0) {
            setPedestriansEstOuest(true);
            vTaskDelay(pdMS_TO_TICKS(PEDESTRIAN_WALK_MS));
            setPedestriansEstOuest(false);
        }

        vTaskDelay(pdMS_TO_TICKS(SUD_NORD_GREEN_SECONDS * 1000));

        setPedestriansSudNord(false);
        setPedestriansEstOuest(false);
        setSudNord(SignalState::Yellow);
        vTaskDelay(pdMS_TO_TICKS(YELLOW_SECONDS * 1000));

        setSudNord(SignalState::Red);
        setEstOuest(SignalState::Red);
        vTaskDelay(pdMS_TO_TICKS(1000));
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

void vtaskPieton(void*) {
    while (true) {
        if (trafficCycleTaskHandle != nullptr) {
            if (PietonSUD.LECTURE() == 1 || PietonNORD.LECTURE() == 1) {
                xTaskNotify(trafficCycleTaskHandle, PED_SUD_NORD, eSetBits);
                buzzer.on();
                vTaskDelay(pdMS_TO_TICKS(400));
                buzzer.off();
            }
            if (PietonEST.LECTURE() == 1 || PietonOUEST.LECTURE() == 1) {
                xTaskNotify(trafficCycleTaskHandle, PED_EST_OUEST, eSetBits);
                buzzer.on();
                vTaskDelay(pdMS_TO_TICKS(400));
                buzzer.off();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskPriorite(void*) {
    while(true) {
    int PriorBouton1 = VoitureSUD.LECTURE();
    int PriorBouton2 = VoitureNORD.LECTURE();
        if((PriorBouton1 == 1 || PriorBouton2 == 1) && priorite == 0) {
            priorite = 1;
            if(priorite == 1) {
                vTaskSuspend(trafficCycleTaskHandle);
                setEstOuest(SignalState::Yellow);
                vTaskDelay(pdMS_TO_TICKS(1000));
                setSudNord(SignalState::Green);
                setEstOuest(SignalState::Red);
                vTaskDelay(pdMS_TO_TICKS(8000));
                vTaskResume(trafficCycleTaskHandle);
                priorite = 0;
            }    
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskFleche(void*) {
    uint32_t notifiedBits = 0;
    while (true) {
        if (VoitureEST.LECTURE() == 1 || VoitureOUEST.LECTURE() == 1) {
            FlecheEST_State = true;
        }
        if (xTaskNotifyWait(0, FLECHE_EST, &notifiedBits, 0) == pdTRUE &&
            (notifiedBits & FLECHE_EST) != 0) {
            FlecheEST_State = false;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskEmergencyCar(void*){// Hugo
    while(1){
        if(1 == ContactUrgence.appuye()){
            setEstOuest(SignalState::Red);
            setSudNord(SignalState::Red);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void vtaskEmegencyStop(void*) {// Hugo
    while (1) {
        if(1 == EmergencyStop.appuye()){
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

    xTaskCreatePinnedToCore(vtaskPriorite, "Priorite", 2048, nullptr, 1, nullptr, 1);
    xTaskCreatePinnedToCore(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, &trafficCycleTaskHandle, 1);
    xTaskCreatePinnedToCore(vtaskPieton, "Pieton", 2048, nullptr, 1, nullptr, 1);
    xTaskCreatePinnedToCore(vtaskFleche, "Fleche", 2048, nullptr, 1, &flecheTaskHandle, 1);
    xTaskCreatePinnedToCore(vtaskEmergencyCar, "EmergencyCar", 2048, nullptr, 2, nullptr, 1);
    xTaskCreatePinnedToCore(vtaskEmegencyStop, "StopUrgence", 2048, nullptr, 2, nullptr, 1);
    xTaskCreatePinnedToCore(vtaskAllGreen, "ToutVert", 2048, nullptr, 2, nullptr, 1);
    xTaskCreatePinnedToCore(vtaskRedmode, "ModeRouge", 2048, nullptr, 2, &redModeTaskHandle,1);
}

void loop() {
    
}
