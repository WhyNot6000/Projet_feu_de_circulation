#include <Arduino.h>

class Buzzer {
    private :
    int broche;

    public :
    Buzzer(int pin);
    void on();
    void off();
    void init();
};
