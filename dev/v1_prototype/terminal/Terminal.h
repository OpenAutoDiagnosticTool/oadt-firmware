// Header Guards
#ifndef TERMINAL_H
#define TERMINAL_H

#include "TerminalConfigSettings.h"

class Terminal {
    public:
        Terminal(TerminalConfigSettings config) : config(config) {}
        virtual ~Terminal() = default;
        virtual void display(char* text);
        virtual char wait_key();
        virtual char* wait_line();
        virtual void clear();

    protected:
        TerminalConfigSettings config;  
};

#endif