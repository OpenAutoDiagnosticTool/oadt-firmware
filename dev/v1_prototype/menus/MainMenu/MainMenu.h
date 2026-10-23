// Header Guards
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include "Terminal.h"
#include "CANController.h"
#include "Menu.h"

class MainMenu : public Menu {
    public:
        int enter() override {};
};

#endif
