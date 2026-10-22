// Header Guards
#ifndef OBD_PARSER_H
#define OBD_PARSER_H

#include <iostream>

class OBDParser {
    public:
        vector<int> get_supported_PIDs();
};

#endif
