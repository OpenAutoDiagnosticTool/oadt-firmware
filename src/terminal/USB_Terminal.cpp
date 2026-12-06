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

int USB_Terminal::display(int number)
{
    printf("%d", number);
    return 0;
}

int USB_Terminal::display(CAN_DFrame frame) {
    // Print Out CAN Dataframe
    display("Response ID: ");
    printf("0x%03X", frame.id);     // Print ID in Hexadecimal
    display("\nResponse DLC: ");
    display(frame.DLC);
    display("\n");
    for (int i=0; i<8; i++) {
        display_byte(frame.Data[i]);
        display("\n");
    }

    return 0;
}


// Overload for displaying a single byte neatly
int USB_Terminal::display_byte(uint8_t byte) {
    static constexpr char hex_digits[] = "0123456789ABCDEF";
    char text[15];

    // Binary, MSB first, into text[0..7]
    for (int i = 0; i < 8; i++) {
        text[i] = ((byte >> (7 - i)) & 1) ? '1' : '0';
    }

    // Create Hexadecimal Representation
    text[8]  = '(';
    text[9] = '0';
    text[10] = 'x';
    text[11]  = hex_digits[byte >> 4];
    text[12] = hex_digits[byte & 0x0F];
    text[13] = ')';
    text[14] = '\0';

    // Print text to terminal
    display(text);
    return 0;
}

// Overload for diplaying a hex value only neatly
int USB_Terminal::display_byte_hex(uint8_t byte) {
    static constexpr char hex_digits[] = "0123456789ABCDEF";
    char text[5];

    // Create Hexadecimal Representation
    text[0] = '0';
    text[1] = 'x';
    text[2]  = hex_digits[byte >> 4];
    text[3] = hex_digits[byte & 0x0F];
    text[4] = '\0';

    // Print text to terminal
    display(text);
    return 0;
}

char USB_Terminal::wait_key() {
    // Very simple method, may want to add terminal echo capabilities
    return (char) (getchar());
}

// Overload of wait_key that accepts a timeout in ms
int USB_Terminal::wait_key(int timeout, char &input) {
    // Keep result as int: storing PICO_ERROR_TIMEOUT (-2) in a char first turns it
    // into 254 (char is unsigned on ARM), so the timeout would never be detected
    int c = getchar_timeout_us(timeout * 1000);
    if (c == PICO_ERROR_TIMEOUT) {
        input = '\0';
        return 1;
    }

    input = (char) c;

    return 0;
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
    bool eof = false;
    int c;

    // Skip leading line endings (also swallows the leftover '\n' of a CRLF pair)
    do {
        c = getchar();
    } while (c == '\n' || c == '\r');

    // Read the rest of the line; keep draining even if it's too long
    while (c != '\n' && c != '\r') {
        if (c == EOF) { eof = true; break; }

        if (c == '\b' || c == 127) {
            // Backspace: drop the last char and erase it on the terminal
            // (Move cursor back, overwrite char with space, move back again)
            if (len > 0) {
                len--;
                printf("\b \b");
            };
        } else if (c == 27) {
            // User backed out,
            return 2;
        } else {
            if (len < MAX_LEN) buf[len] = static_cast<char>(c);
            printf("%c", c);
            len++;
        }
        c = getchar();
    }

    if (eof || len == 0 || len > MAX_LEN) return 1;

    // Hex: 0xnn
    if (buf[0] == '0' && buf[1] == 'x' || buf[1] == 'X') {
        if (len != 4) return 1;

        uint8_t val = 0;
        for (size_t i = 2; i < 4; i++) {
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

// Set cursor to home position, allowing for rewriting of terminal without clearing screen
int USB_Terminal::home() {
    // Send VT100 home code to terminal
    return(display("\x1b[H"));
}

// Hide Cursor Method
int USB_Terminal::hide_cursor() {
    // Send VT100 Hide Cursor code to terminal
    return(display("\x1b[?25l"));
}

// Ckear Terminal Method
int USB_Terminal::clear() {
    // Send VT100 clear code to terminal
    return(display("\033[3J\033[2J\033[H"));
}

int USB_Terminal::clear_eol() {
    return(display("\x1b[K"));
}

int USB_Terminal::clear_below() {
    return(display("\x1b[J"));
}

// Move cursor to a column on the current line (1 = leftmost), used for multi-column layouts
int USB_Terminal::set_column(int column) {
    // Send VT100 cursor horizontal absolute code to terminal
    printf("\x1b[%dG", column);
    return 0;
}