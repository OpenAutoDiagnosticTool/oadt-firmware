// Header Guards
#ifndef CAN_FRAME_H
#define CAN_FRAME_H

// Define CAN_DFrame Structure
// (For CAN Standard Dataframes)
struct CAN_DFrame {
    uint16_t id;
    uint8_t DLC;
    uint8_t Data[8] = {0};

    // Support for Extended Data Frames
    uint32_t e_id = 0;
    bool extended = false;
};

#endif