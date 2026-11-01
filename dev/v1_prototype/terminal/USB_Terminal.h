// Header Guards
#ifndef USB_TERMINAL_H
#define USB_TERMINAL_H

class USB_Terminal {
    public:
        int init();
        int display(const char* text);
        char wait_key();
        int wait_line(char buf[32]);
        int clear();

};

#endif