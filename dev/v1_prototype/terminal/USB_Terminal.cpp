#include "USB_Terminal.h"
#include "pico/stdio.h"
#include <stdio.h>
#include <cstdint>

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
    int in;
    do {
        in = getchar();
    } while (in == '\n' || in == '\r');

    // Simple Method, echo letters onto terminal until "Enter" entered or max letters entered
    for (int n  = 0; n < 32; n++) {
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
        
        int in = getchar();
    }

    // Somehow, the loop returned here - fail condition.
    return 1;
}

// Single-Byte Input Parsing
int USB_Terminal::wait_byte(uint8_t &user_input) {
    constexpr size_t MAX_LEN = 16;
    char buf[MAX_LEN];
    size_t len = 0;
    bool bad = false;
    int c;

    // Skip leading line endings (also swallows the leftover '\n' of a CRLF pair)
    do {
        c = getchar();
    } while (c == '\n' || c == '\r');

    // Read the rest of the line; keep draining even if it's too long
    while (c != '\n' && c != '\r') {
        if (c == EOF) { bad = true; break; }
        if (len < MAX_LEN) buf[len++] = static_cast<char>(c);
        else bad = true;
        c = getchar();
    }

    if (bad || len == 0) return 1;

    // Hex: hxx
    if (buf[0] == 'h') {
        if (len != 3) return 1;

        uint8_t val = 0;
        for (size_t i = 1; i < 3; i++) {
            char ch = buf[i];
            uint8_t nibble;

            if (ch >= '0' && ch <= '9')      nibble = ch - '0';
            else if (ch >= 'a' && ch <= 'f') nibble = ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F') nibble = ch - 'A' + 10;
            else return 1;

            val = (uint8_t)((val << 4) | nibble);
        }
        user_input = val;
        return 0;
    }

    // Binary: bxxxxxxxx
    if (buf[0] == 'b') {
        if (len != 9) return 1;

        uint8_t val = 0;
        for (size_t i = 1; i < 9; i++) {
            if (buf[i] != '0' && buf[i] != '1') return 1;
            val = (uint8_t)((val << 1) | (buf[i] - '0'));
        }
        user_input = val;
        return 0;
    }

    // Decimal: 0-127
    int val = 0;
    for (size_t i = 0; i < len; i++) {
        if (buf[i] < '0' || buf[i] > '9') return 1;
        val = val * 10 + (buf[i] - '0');
        if (val > 127) return 1;
    }
    user_input = (uint8_t) val;
    return 0;
}

int USB_Terminal::clear() {
    // Send VT100 clear code to terminal
    return(display("\033[3J\033[2J\033[H"));
}

