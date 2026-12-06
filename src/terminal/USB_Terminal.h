// Header Guards
#ifndef USB_TERMINAL_H
#define USB_TERMINAL_H

#include <cstdint>
#include "can/CANFrame.h"

class USB_Terminal {
    public:
        int init();
        int display(const char* text);
        int display(int number);
        int display(CAN_DFrame frame);
        int display_byte(uint8_t byte);
        int display_byte_hex(uint8_t byte);
        char wait_key();
        int wait_key(int timeout, char &input);
        int wait_line(char buf[32]);
        int wait_byte(uint8_t &user_input);
        int home();
        int hide_cursor();
        int clear();
        int clear_eol();
        int clear_below();
        int set_column(int column);
};

#endif