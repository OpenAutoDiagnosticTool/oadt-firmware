// Header Guards
#ifndef USB_TERMINAL_H
#define USB_TERMINAL_H

#include <cstdint>

class USB_Terminal {
    public:
        int init();
        int display(const char* text);
        int display_byte(uint8_t byte);
        char wait_key();
        int wait_line(char buf[32]);
        int wait_byte(uint8_t &user_input);
        int clear();

};

#endif