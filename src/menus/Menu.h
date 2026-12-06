// Header Guards
#ifndef MENU_H
#define MENU_H

#include "terminal/USB_Terminal.h"

// Define menu ID layout
enum class MenuID {Main, Config, Sensor, DTC};

class Menu {
public:
    // Base Constructor (All Children NEED id & terminal!)
    constexpr Menu(
        MenuID id,
        USB_Terminal* terminal
    ) : 
    id_(id), 
    terminal_(terminal) {};

    virtual ~Menu() = default;
    virtual int enter() = 0;
    virtual void shutdown() {};

protected:
    MenuID id_;
    USB_Terminal* terminal_;
};

#endif