#include "BoutonPullup.h"

BOUTONPullup::BOUTONPullup(uint8_t pin)
{
    _pin = pin;
}

void BOUTONPullup::begin()
{
    pinMode(_pin, INPUT_PULLUP);   // la broche reste a HIGH tant qu'on n'appuie pas
}

bool BOUTONPullup::appuye()
{
    return digitalRead(_pin) == LOW;
}

bool BOUTONPullup::relache()
{
    return digitalRead(_pin) == HIGH;
}
