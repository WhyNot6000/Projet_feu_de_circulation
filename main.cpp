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

void setup() {
    xTaskCreate(vtaskTrafficCycle, "TrafficCycle", 2048, nullptr, 1, nullptr);
}

void loop() {}
