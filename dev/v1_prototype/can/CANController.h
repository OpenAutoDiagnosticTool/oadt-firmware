// Header Guards
#ifndef CAN_CONTROLLER_H
#define CAN_CONTROLLER_H

// Include CANFrame Datatype
#include "CANFrame.h"

// Define CANController Interface
class CANController {
    public:
        // Default Virtual Destructor
        virtual ~CANController() = default;

        // Default Init, Can Be Overwritten
        virtual int init() = 0;
        
        // Default Shutdown, Can Be Overwritten
        virtual void shutdown() {};

        // Interface Contract 
        virtual int set_bitrate(int rate) = 0;
        virtual int transmit(CAN_DFrame frame) = 0;
        virtual int receive(CAN_DFrame &frame) = 0;
};

#endif