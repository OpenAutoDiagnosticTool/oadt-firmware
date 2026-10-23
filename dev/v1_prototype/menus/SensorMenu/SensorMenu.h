// Header Guards
#ifndef SENSOR_DATA_MENU_H
#define SENSOR_DATA_MENU_H

#include "Terminal.h"
#include "CANController.h"
#include "Menu.h"

class SensorMenu : public Menu {
    public:
        int enter() override {};
};

#endif