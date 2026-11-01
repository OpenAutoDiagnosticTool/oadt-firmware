#include "USB_Terminal.h"
#include "pico/stdio.h"
#include <stdio.h>

int USB_Terminal::init() { 
    stdio_flush();
    return 0;
}

int USB_Terminal::display(const char* text) {
    // Check if char pointer exists and is valid
    if (text == nullptr) return 1;
    if (*text == '\0') return 1;

    // Use standard terminal print
    printf("%s", text);

    return 0;
}

char USB_Terminal::wait_key() {
    // Very simple method, may want to add terminal echo capabilities
    return (char) (getchar());
}

// Filters for alphanumeric 
int USB_Terminal::wait_line(char buf[33]) {
    // Simple Method, echo letters onto terminal until "Enter" entered or max letters entered
    for (int n  = 0; n < 32; n++) {
        // Get input
        int in = getchar();
        
        // Check if input is "Enter" key
        if (in == 0x0D) {
            buf[n] = '\0';
            return 0;
        }

        // Parse for letters and numbers
        if (48 <= in <= 57 || 65 <= in <= 90 || 97 <= in <= 122 && n < 31) {
            // Echo letter/number to terminal
            printf("%c", in);

            // Insert character into buffer
            buf[n] = in;
        } else {
            continue;
        }
    }

    // Somehow, the loop returned here - fail condition.
    return 1;
}

int USB_Terminal::clear() {
    // Send VT100 clear code to terminal
    return(display("\033[3J\033[2J\033[H"));
}

