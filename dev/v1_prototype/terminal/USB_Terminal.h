// Header Guards
#ifndef USB_TERMINAL_H
#define USB_TERMINAL_H

class USB_Terminal {
    public:
        void display(char* text);
        char wait_key();
        char* wait_line();
        void clear();

};

#endif