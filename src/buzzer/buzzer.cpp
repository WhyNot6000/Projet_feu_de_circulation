#include "Buzzer.h"

Buzzer::Buzzer(int pin){
    broche = pin;
}

void Buzzer::init(){
    pinMode(broche, OUTPUT);
    digitalWrite(broche, LOW);
}

void Buzzer::on(){
    digitalWrite(broche, HIGH);
}

void Buzzer::off(){
    digitalWrite(broche, LOW);
}
