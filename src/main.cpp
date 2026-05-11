#include <Arduino.h>
#include "app/desk_companion_app.h"

DeskCompanionApp app;

void setup()
{
    app.setup();
}

void loop()
{
    app.loop();
}