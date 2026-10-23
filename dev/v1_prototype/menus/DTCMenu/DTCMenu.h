// Header Guards
#ifndef DTC_MENU_H
#define DTC_MENU_H

#include "Terminal.h"
#include "CANController.h"
#include "Menu.h"

class DTCMenu : public Menu {
    public:
        int enter() override {};
};

#endif
