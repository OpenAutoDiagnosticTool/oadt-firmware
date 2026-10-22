// Header Guards
#ifndef TERMINAL_H
#define TERMINAL_H

#include "TerminalConfigSettings.h"

class Terminal {
    public:
        int init(TerminalConfigSettings);
        void display(char* text);
        char wait_key();
        char* wait_line();
        void clear();

    protected:
        TerminalConfigSettings config;  
};

#endif