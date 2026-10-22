// Header Guards
#ifndef MENU_H
#define MENU_H

#include "terminal/Terminal.h"
#include "can/CANController.h"

// Define menu ID layout
enum class MenuID {Main, Config, Sensor, DTC};

class Menu {
public:
    Menu(MenuID id) : id(id) {}
    virtual ~Menu() = default;
    virtual int enter() = 0;
    virtual void shutdown() {};

protected:
    MenuID id;
    CANController* can;
    Terminal* terminal;
    MenuConfigSettings config; 
};

#endif