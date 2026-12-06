#include "OBDParser.h"
#include <cstdio>
#include <string>

int OBDParser::convert_sensor_data(
    uint8_t PID, 
    uint8_t* data, 
    uint8_t data_length,
    char* cb,
    int buf_len) {

    static constexpr uint8_t PID_LEN[201] = {
        //  0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
        4,  4,  2,  2,  1,  1,  1,  1,  1,  1,  1,  1,  2,  1,  1,  1,   // 0x00
        2,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  1,  1,  1,  2,   // 0x10
        4,  2,  2,  2,  4,  4,  4,  4,  4,  4,  4,  4,  1,  1,  1,  1,   // 0x20
        1,  2,  2,  1,  4,  4,  4,  4,  4,  4,  4,  4,  2,  2,  2,  2,   // 0x30
        4,  4,  2,  2,  2,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  4,   // 0x40
        4,  1,  1,  2,  2,  2,  2,  2,  2,  2,  1,  1,  1,  2,  2,  1,   // 0x50
        4,  1,  1,  2,  5,  2,  5,  3,  3,  7,  5,  5,  5, 11,  9,  3,   // 0x60
       10,  6,  5,  5,  5,  7,  7,  5,  9,  9,  7,  7,  9,  1,  1, 13,   // 0x70
        4, 41, 41,  9,  1, 10,  5,  5, 13, 41, 41,  7, 17,  1,  1,  7,   // 0x80
        3,  5,  2,  3, 12,  0,  0,  0,  9,  9,  6,  4, 17,  4,  2,  9,   // 0x90
        4,  9,  2,  9,  4,  4,  4,  4,  4,  4,  0,  0,  0,  0,  0,  0,   // 0xA0
        0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,   // 0xB0
        4,  0,  0,  2,  8,  4,  7,  2,  1                                // 0xC0
    };

    // Return 1, "Invalid Number of Bytes"
    if (PID_LEN[PID] == 0 || PID_LEN[PID] != data_length) return 1;

    std::string additional_parser_string = "";

    switch(PID) {
        // 200 (0xC8) SAEJ1979 Standard PID's as part of OBD-II Service Mode 1 specifications.
        // All Single-Frame Service Mode-1 PID's Supported

        case 0x00:
            // PIDs supported [0x01 - 0x20]
            snprintf(cb, buf_len, "SUPPORTED PIDS 0x01-0x20: %02X %02X %02X %02X",
                data[0], data[1], data[2], data[3]);
            break;

        case 0x04:
            // Calculated Engine Load (%)
            snprintf(cb, buf_len, "ENGINE LOAD: %u %%", (data[0] * 100u) / 255u);
            break;

        case 0x05:
            // Engine coolant temperature (°C)
            snprintf(cb, buf_len, "COOLANT TEMP: %d °C", (data[0] - 40));
            break;

        case 0x06:
            // Short term fuel trim - Bank 1 (%)
            snprintf(cb, buf_len, "SHORT TERM FUEL TRIM BANK 1: %u %%", (data[0] * 100u / 128u) - 100u);
            break;

        case 0x07:
            // Long term fuel trim - Bank 1 (%)
            snprintf(cb, buf_len, "LONG TERM FUEL TRIM BANK 1: %u %%", (data[0] * 100u / 128u) - 100u);
            break;

        case 0x08:
            // Short term fuel trim - Bank 2 (%)
            snprintf(cb, buf_len, "SHORT TERM FUEL TRIM BANK 2: %u %%", (data[0] * 100u / 128u) - 100u);
            break;

        case 0x09:
            // Long term fuel trim - Bank 2 (%)
            snprintf(cb, buf_len, "LONG TERM FUEL TRIM BANK 2: %u %%", (data[0] * 100u / 128u) - 100u);
            break;

        case 0x0A:
            // Fuel pressure (kPa)
            snprintf(cb, buf_len, "FUEL PRESSURE: %u kPa", (data[0] * 3u));
            break;

        case 0x0B:
            // Intake manifold absolute pressure (kPa)
            snprintf(cb, buf_len, "INTAKE MANIFOLD ABSOLUTE PRESSURE: %u kPa", data[0]);
            break;

        case 0x0C:
            // Engine speed (rpm)
            snprintf(cb, buf_len, "ENGINE SPEED: %u RPM", ((data[0] * 256u) + data[1]) / 4);
            break;

        case 0x0D:
            // Vehicle speed (km/hr)
            snprintf(cb, buf_len, "VEHICLE SPEED: %u km/hr", data[0]);
            break;

        case 0x0E:
            // Timing advance (degrees)
            snprintf(cb, buf_len, "TIMING ADVANCE: %d °", (data[0] / 2) - 64);
            break;

        case 0x0F:
            // Intake air temperature
            snprintf(cb, buf_len, "INTAKE AIR TEMP: %d °C", data[0] - 40);
            break;

        case 0x10:
            // Air flow rate from mass air flow sensor
            snprintf(cb, buf_len, "AIR FLOW RATE FROM MAF %u g/s", ((data[0] * 256u) + data[1]) / 100u);
            break;

        case 0x11:
            // Absolute throttle position (%)
            snprintf(cb, buf_len, "ABSOLUTE THROTTLE POSITION: %u %%", (data[0] * 100u) / 255u);
            break;
        
        case 0x12:
            // Commanded secondary air status

            switch(data[0]) {
                case 1:
                    additional_parser_string = "Upstream of Catalytic Converter";
                    break;
                case 2:
                    additional_parser_string = "Downstream of Catalytic Converter";
                    break;
                case 4:
                    additional_parser_string = "From the Outside Atmosphere / Off";
                    break;
                case 8:
                    additional_parser_string = "Pump On for Diagnostics";
                    break;
                default:
                    additional_parser_string = "INVALID RESPONSE";
                    break;
            }
            snprintf(cb, buf_len, "COMMANDED SECONDARY AIR STATUS: %s", additional_parser_string.c_str());
            break;
        
        case 0x13:
            additional_parser_string = "B1(";
            if (data[0] & 0x01) additional_parser_string.append("S1, ");
            if (data[0] & 0x02) additional_parser_string.append("S2, ");
            if (data[0] & 0x04) additional_parser_string.append("S3, ");
            if (data[0] & 0x08) additional_parser_string.append("S4, ");

            additional_parser_string.append(") B2(");
            if (data[0] & 0x10) additional_parser_string.append("S1, ");
            if (data[0] & 0x20) additional_parser_string.append("S2, ");
            if (data[0] & 0x40) additional_parser_string.append("S3, ");
            if (data[0] & 0x80) additional_parser_string.append("S4, ");
            additional_parser_string.append(")");

            // Oxygen sensors present (2 banks, 4 sensors per bank)
            snprintf(cb, buf_len, "OXYGEN SENSORS PRESENT: %s", additional_parser_string.c_str());
            break;

        case 0x14:
        case 0x15:
        case 0x16:
        case 0x17:
        case 0x18:
        case 0x19:
        case 0x1A:
        case 0x1B:
            // Oxygen sensor voltage and short term fuel trim
            snprintf(cb, buf_len, "OXYGEN SENSOR %u: %.3f V, FUEL TRIM: %u %%",
                     PID - 0x13,
                     data[0] / 200.0f,
                     (data[1] * 100u / 128u) - 100u);
            break;

        case 0x1C:
            additional_parser_string = "";
            

            switch(data[0]) {
                case 1:
                    additional_parser_string = "OBD-II as defined by the CARB (1)";
                    break;
                case 2:
                    additional_parser_string = "OBD as defined by the EPA (2)";
                    break;
                case 3:
                    additional_parser_string = "OBD and OBD-II (3)";
                    break;
                case 4:
                    additional_parser_string = "OBD-I (4)";
                    break;
                case 5:
                    additional_parser_string = "NOT OBD COMPLIANT! (5)";
                    break;
                case 6:
                    additional_parser_string = "EOBD (Europe) (6)";
                    break;
                case 7:
                    additional_parser_string = "EOBD and OBD-II (7)";
                    break;
                case 8:
                    additional_parser_string = "EOBD and OBD (8)";
                    break;
                case 9:
                    additional_parser_string = "EOBD, OBD, and OBD II (9)";
                    break;
                case 10:
                    additional_parser_string = "JOBD (Japan) (10)";
                    break;
                case 11:
                    additional_parser_string = "JOBD and OBD II (11)";
                    break;
                case 12:
                    additional_parser_string = "JOBD and EOBD (12)";
                    break;
                case 13:
                    additional_parser_string = "JOBD, EOBD, and OBD II (13)";
                    break;
                case 14:
                    additional_parser_string = "OBD, EOBD, and KOBD (14)";
                    break;
                case 15:
                    additional_parser_string = "OBD, OBD II, EOBD, and KOBD (15)";
                    break;
                case 17:
                    additional_parser_string = "EMD (17)";
                    break;
                case 18:
                    additional_parser_string = "EMD+ (18)";
                    break;
                case 19:
                    additional_parser_string = "HD OBD-C (19)";
                    break;
                case 20:
                    additional_parser_string = "HD OBD (20)";
                    break;
                case 21:
                    additional_parser_string = "WWH OBD (21)";
                    break;
                case 23:
                    additional_parser_string = "HD EOBD-I (23)";
                    break;
                case 24:
                    additional_parser_string = "HD EOBD-I N (24)";
                    break;
                case 25:
                    additional_parser_string = "HD EOBD-II (25)";
                    break;
                case 26:
                    additional_parser_string = "HD EOBD-II N (26)";
                    break;
                case 27:
                    additional_parser_string = "Heavy Duty ZEV (27)";
                    break;
                case 28:
                    additional_parser_string = "OBDBr-1 (28)";
                    break;
                case 29:
                    additional_parser_string = "OBDBr-2 (29)";
                    break;
                case 30:
                    additional_parser_string = "KOBD (30)";
                    break;
                case 31:
                    additional_parser_string = "IOBD I (31)";
                    break;
                case 32:
                    additional_parser_string = "IOBD II (32)";
                    break;
                case 33:
                    additional_parser_string = "HD EOBD-IV (33)";
                    break;
                case 34:
                    additional_parser_string = "OBD, OBD-II, and HD OBD (34)";
                    break;
                case 35:
                    additional_parser_string = "OBDBr-3 (35)";
                    break;
                default:
                    additional_parser_string = "UNKNOWN OBD STANDARD!";
                    break;
            }

            // OBD standards this vehicle conforms to
            snprintf(cb, buf_len, "OBD STANDARD: %s", additional_parser_string.c_str());
            break;

        case 0x1D:
            // Oxygen sensors present (4 banks)
            additional_parser_string = "B1(";
            if (data[0] & 0x01) additional_parser_string.append("S1, ");
            if (data[0] & 0x02) additional_parser_string.append("S2, ");

            additional_parser_string.append(") B2(");
            if (data[0] & 0x10) additional_parser_string.append("S1, ");
            if (data[0] & 0x20) additional_parser_string.append("S2, ");

            additional_parser_string.append(") B3(");
            if (data[0] & 0x10) additional_parser_string.append("S1, ");
            if (data[0] & 0x20) additional_parser_string.append("S2, ");

            additional_parser_string.append(") B4(");
            if (data[0] & 0x10) additional_parser_string.append("S1, ");
            if (data[0] & 0x20) additional_parser_string.append("S2, ");
            additional_parser_string.append(")");

            // Oxygen sensors present (4 banks, 2 sensors per bank)
            snprintf(cb, buf_len, "OXYGEN SENSORS PRESENT: %s", additional_parser_string.c_str());
            break;

        case 0x1E:
            // Auxiliary input status
            snprintf(cb, buf_len, "AUXILIARY INPUT STATUS: %s",
                     (data[0] & 0x01) ? "ACTIVE" : "INACTIVE");
            break;

        case 0x1F:
            // Run time since engine start (seconds)
            snprintf(cb, buf_len, "RUNTIME SINCE ENGINE START: %u s", (data[0] * 256u) +  data[1]);
            break;

        case 0x20:
            // PIDs supported [0x21 - 0x40]
            snprintf(cb, buf_len, "SUPPORTED PIDS 0x21-0x40: %02X %02X %02X %02X",
                data[0], data[1], data[2], data[3]);
            break;
        
        case 0x21:
            // Distance traveled with malfunction indicator lamp (MIL) on (km)
            snprintf(cb, buf_len, "DISTANCE TRAVELED WITH MIL ON: %u km", (data[0] * 256u) + data[1]);
            break;
        
        case 0x22:
            // Fuel rail pressure relative to manifold vacuum (kPa)
            snprintf(cb, buf_len, "FUEL RAIL PRESSURE: %.3f kPa",
                        ((data[0] * 256.0f) + data[1]) * 0.079f);
            break;

        case 0x23:
            // Fuel rail gauge pressure (kPa)
            snprintf(cb, buf_len, "FUEL RAIL GAUGE PRESSURE: %u kPa",
                     ((data[0] * 256u) + data[1]) * 10u);
            break;

        // Wide-range oxygen sensors
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
            // Oxygen sensor air-fuel equivalence ratio and voltage
            snprintf(cb, buf_len, "OXYGEN SENSOR %u: LAMBDA %.4f, VOLTAGE %.4f V",
                     PID - 0x23,
                     ((data[0] * 256.0f) + data[1]) / 32768.0f,
                     ((data[2] * 256.0f) + data[3]) / 8192.0f);
            break;

        case 0x2C:
            // Commanded EGR (%)
            snprintf(cb, buf_len, "COMMANDED EGR: %u %%", (data[0] * 100u) / 255u);
            break;

        case 0x2D:
            // EGR error (%)
            snprintf(cb, buf_len, "EGR ERROR: %u %%", (data[0] * 100u / 128u) - 100u);
            break;

        case 0x2E:
            // Commanded evaporative purge (%)
            snprintf(cb, buf_len, "COMMANDED EVAPORATIVE PURGE: %u %%", (data[0] * 100u) / 255u);
            break;

        case 0x2F:
            // Fuel tank level (%)
            snprintf(cb, buf_len, "FUEL TANK LEVEL: %u %%", (data[0] * 100u) / 255u);
            break;

        case 0x30:
            // Warm-ups since codes cleared
            snprintf(cb, buf_len, "WARM-UPS SINCE CODES CLEARED: %u", data[0]);
            break;

        case 0x31:
            // Distance traveled since codes cleared (km)
            snprintf(cb, buf_len, "DISTANCE SINCE CODES CLEARED: %u km", (data[0] * 256u) + data[1]);
            break;

        case 0x32:
            // Evaporative system vapor pressure (Pa)
            snprintf(cb, buf_len, "EVAP SYSTEM VAPOR PRESSURE: %.2f Pa",
                     (int16_t)((data[0] * 256u) + data[1]) / 4.0f);
            break;

        case 0x33:
            // Absolute barometric pressure (kPa)
            snprintf(cb, buf_len, "ABSOLUTE BAROMETRIC PRESSURE: %u kPa", data[0]);
            break;

        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
        case 0x38:
        case 0x39:
        case 0x3A:
        case 0x3B:
            // Oxygen sensor air-fuel equivalence ratio and voltage
            snprintf(cb, buf_len, "OXYGEN SENSOR %u: LAMBDA %.4f, CURRENT %.4f V",
                     PID - 0x23,
                     ((data[0] * 256.0f) + data[1]) / 32768.0f,
                     ((data[2] * 256.0f) + data[3]) / 256.0f - 128.0f);
            break;

        case 0x3C:
        case 0x3D:
        case 0x3E:
        case 0x3F:
            // Catalyst temperature
            snprintf(cb, buf_len, "CATALYST TEMPERATURE SENSOR %u: %.1f °C",
                     PID - 0x33,
                     ((data[0] * 256.0f) + data[1]) / 10.0f - 40.0f);
            break;

        case 0x40:
            // PIDs supported [0x41 - 0x60]
            snprintf(cb, buf_len, "SUPPORTED PIDS 0x41-0x60: %02X %02X %02X %02X",
                     data[0], data[1], data[2], data[3]);
            break;  

        case 0x42:
            // Control module voltage (V)
            snprintf(cb, buf_len, "CONTROL MODULE VOLTAGE: %.3f V",
                     ((data[0] * 256.0f) + data[1]) / 1000.0f);
            break;

        case 0x43:
            // Absolute load value (%)
            snprintf(cb, buf_len, "ABSOLUTE LOAD: %.2f %%",
                     ((data[0] * 256.0f) + data[1]) * 100.0f / 255.0f);
            break;

        case 0x44:
            // Commanded air-fuel equivalence ratio
            snprintf(cb, buf_len, "COMMANDED AIR FUEL EQUIVALENCE RATIO: %.4f",
                     ((data[0] * 256.0f) + data[1]) * 2.0f / 65536.0f);
            break;

        case 0x45:
            // Relative throttle position (%)
            snprintf(cb, buf_len, "RELATIVE THROTTLE POSITION: %.1f %%",
                     (data[0] * 100.0f) / 255.0f);
            break;

        case 0x46:
            // Ambient air temperature (°C)
            snprintf(cb, buf_len, "AMBIENT AIR TEMP: %d °C", data[0] - 40);
            break;

        case 0x47:
        case 0x48:
        case 0x49:
        case 0x4A:
        case 0x4B:
            // Absolute throttle position B/C and accelerator pedal position D/E/F
            snprintf(cb, buf_len, "THROTTLE / ACCELERATOR POSITION %c: %u %%",
                     'B' + (PID - 0x71),
                     (data[0] * 100u) / 255u);
            break;

        case 0x4C:
            // Commanded throttle actuator (%)
            snprintf(cb, buf_len, "COMMANDED THROTTLE ACTUATOR: %u %%",
                     (data[0] * 100u) / 255u);
            break;

        case 0x4D:
            // Time run with MIL on (minutes)
            snprintf(cb, buf_len, "TIME RUN WITH MIL ON: %u min",
                     (data[0] * 256u) + data[1]);
            break;

        case 0x4E:
            // Time since trouble codes cleared (minutes)
            snprintf(cb, buf_len, "TIME SINCE TROUBLE CODES CLEARED: %u min",
                     (data[0] * 256u) + data[1]);
            break;

        case 0x4F:
            // Maximum values for sensors
            snprintf(cb, buf_len, "MAX SENSOR VALUES: LAMBDA %u, VOLTAGE %u V, CURRENT %u mA, MAP %u kPa",
                     data[0], data[1], data[2], data[3] * 10u);
            break;

        case 0x50:
            // Maximum MAF air flow rate (g/s)
            snprintf(cb, buf_len, "MAXIMUM MAF AIR FLOW RATE: %u g/s", data[0] * 10u);
            break;

        case 0x52:
            // Ethanol Fuel Percentage (%)
            snprintf(cb, buf_len, "ETHANOL FUEL CONTENT: %u %%",
                     (data[0] * 100u) / 255u);
            break;

        case 0x53:
            // Absolute evaporative system vapor pressure (kPa)
            snprintf(cb, buf_len, "ABSOLUTE EVAP SYSTEM VAPOR PRESSURE: %.3f kPa",
                     ((data[0] * 256.0f) + data[1]) / 200.0f);
            break;

        case 0x54:
            // Evaporative system vapor pressure (Pa)
            snprintf(cb, buf_len, "EVAP SYSTEM VAPOR PRESSURE: %d Pa",
                     (int16_t)((data[0] * 256u) + data[1]));
            break;

        case 0x59:
            // Fuel rail absolute pressure (kPa)
            snprintf(cb, buf_len, "FUEL RAIL ABSOLUTE PRESSURE: %u kPa",
                     ((data[0] * 256u) + data[1]) * 10u);
            break;

        case 0x5A:
            // Relative accelerator pedal position (%)
            snprintf(cb, buf_len, "RELATIVE ACCELERATOR PEDAL POSITION: %u %%",
                     (data[0] * 100u) / 255u);
            break;

        case 0x5B:
            // Hybrid battery pack remaining life (%)
            snprintf(cb, buf_len, "HYBRID BATTERY REMAINING LIFE: %u %%",
                     (data[0] * 100u) / 255u);
            break;

        case 0x5C:
            // Engine oil temperature (°C)
            snprintf(cb, buf_len, "ENGINE OIL TEMPERATURE: %d °C", data[0] - 40);
            break;

        case 0x5D:
            // Fuel injection timing (degrees)
            snprintf(cb, buf_len, "FUEL INJECTION TIMING: %.3f °",
                     ((data[0] * 256.0f) + data[1]) / 128.0f - 210.0f);
            break;

        case 0x5E:
            // Engine fuel rate (L/hr)
            snprintf(cb, buf_len, "ENGINE FUEL RATE: %.2f L/hr",
                     ((data[0] * 256.0f) + data[1]) / 20.0f);
            break;

        case 0x60:
            // PIDs supported [0x61 - 0x80]
            snprintf(cb, buf_len, "SUPPORTED PIDS 0x61-0x80: %02X %02X %02X %02X",
                     data[0], data[1], data[2], data[3]);
            break;

        case 0x61:
            // Driver's Demand - Engine Percent Torque
            snprintf(cb, buf_len, "DRIVER DEMAND ENGINE TORQUE: %d %%",
                     data[0] - 125);
            break;

        case 0x62:
            // Actual Engine Percent Torque
            snprintf(cb, buf_len, "ACTUAL ENGINE TORQUE: %d %%",
                     data[0] - 125);
            break;

        case 0x63:
            // Engine reference torque (Nm)
            snprintf(cb, buf_len, "ENGINE REFERENCE TORQUE: %u Nm",
                     (data[0] * 256u) + data[1]);
            break;

        // PID's After 0x63 Are Either Specialized (No Public Information) or Overly Complicated
        case 0x80:
            // PIDs supported [0x81 - 0xA0]
            snprintf(cb, buf_len, "SUPPORTED PIDS 0x81-0xA0: %02X %02X %02X %02X",
                     data[0], data[1], data[2], data[3]);
            break;

        case 0x8E:
            // Engine Friction - Percent Torque
            snprintf(cb, buf_len, "ENGINE FRICTION PERCENT TORQUE: %d",
                    data[0] - 125u);
            break;
                
        case 0xA2:
            // Cylinder fuel rate (mg/stroke)
            snprintf(cb, buf_len, "CYLINDER FUEL RATE: %.3f mg/stroke",
                     ((data[0] * 256.0f) + data[1]) / 32.0f);
            break;

        case 0xA4:
            // Transmission actual gear ratio
            if (data[0] & 0x02) {
                snprintf(cb, buf_len, "TRANSMISSION ACTUAL GEAR RATIO: %.3f",
                     ((data[2] * 256.0f) + data[3]) / 1000.0f);
            } else {
                snprintf(cb, buf_len, "NOT SUPPORTED!");
            }
            
            break;

        case 0xA5:
            // Commanded diesel exhaust fluid dosing (%)
            snprintf(cb, buf_len, "COMMANDED DIESEL EXHAUST FLUID DOSING: %.1f %%",
                     data[1] / 2.0f);
            break;

        case 0xA6:
            // Odometer (km)
            snprintf(cb, buf_len, "ODOMETER: %.1f km",
                     ((uint32_t)data[0] << 24 |
                      (uint32_t)data[1] << 16 |
                      (uint32_t)data[2] << 8 |
                      (uint32_t)data[3]) / 10.0f);
            break;

        case 0xC0:
            // PIDs supported [0xC1 - 0xE0]
            snprintf(cb, buf_len, "SUPPORTED PIDS 0xC1-0xE0: %02X %02X %02X %02X",
                     data[0], data[1], data[2], data[3]);
            break;

        case 0xC7:
            // Distance since reflash or module replacement (km)
            snprintf(cb, buf_len, "DISTANCE SINCE REFLASH OR MODULE REPLACEMENT: %u km",
                     (data[0] * 256u) + data[1]);
            break;

        case 0xC8:
            // NOx and particulate control diagnostic warning lamp status
            snprintf(cb, buf_len, "NOX / PARTICULATE CONTROL WARNING LAMP STATUS: 0x%02X",
                     data[0]);
            break;
        default:
            // PID not supported (SAD)
            return 2;
        
    }

    return 0;

}

int OBDParser::convert_DTC(uint16_t dtc, char buf[6]) {
    static constexpr char hex_string[] = "0123456789ABCDEF";

    // Convert raw DTC_Data into 5-digit character code (simple)
    switch(dtc >> 14) {
        case 0:
            buf[0] = 'P';
            break;
        case 1:
            buf[0] = 'C';
            break;
        case 2:
            buf[0] = 'B';
            break;
        case 3:
            buf[0] = 'U';
            break;
        default:
            // If this default statement executes, god help you.
            return 1;
    }

    buf[1] = '0' + ((dtc >> 12) & 3);
    buf[2] = hex_string[((dtc >> 8) & 0x0F)];
    buf[3] = hex_string[((dtc >> 4) & 0x0F)];
    buf[4] = hex_string[(dtc & 0x0F)];
    buf[5] = '\0'; // Null-terminate the string
    return 0;
}

int OBDParser::convert_NRC(uint8_t nrc, char* cb, int buf_len) {
    // Convert Negative Response Code (7F [service] [nrc]) into readable text
    switch(nrc) {
        case 0x11:
            snprintf(cb, buf_len, "service not supported");
            break;
        case 0x12:
            snprintf(cb, buf_len, "sub-function not supported");
            break;
        case 0x13:
            snprintf(cb, buf_len, "incorrect message length");
            break;
        case 0x22:
            snprintf(cb, buf_len, "conditions not correct (turn engine off, ignition on)");
            break;
        case 0x31:
            snprintf(cb, buf_len, "request out of range");
            break;
        case 0x78:
            snprintf(cb, buf_len, "response pending");
            break;
        default:
            // NRC not recognized, still display raw code
            snprintf(cb, buf_len, "unknown reason (NRC 0x%02X)", nrc);
            return 1;
    }

    return 0;
}
