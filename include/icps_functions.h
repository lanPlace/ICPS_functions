#ifndef ICPS_FUNCTIONS_H
#define ICPS_FUNCTIONS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

    int32_t calculate_Voltage(
        const int16_t* raw_data,
        int32_t rows,
        int32_t cols,
        double correctedRawScale, 
        double* volts);

    int32_t calculate_Pressure(
        const double* volts,
        const double IMAP,
        const double sensorScale,
        const double sensorOffset,
        int32_t rows,
        int32_t cols,
        double* pressure
    );

    int32_t calculate_AHRR(
        const double* pressure,
        const double* volume,
        double* ahrr
    );

    int32_t combustion_analysis(
        const double* ahrr,
        double wc_LPF,
        double wc_low_BPF,
        double wc_high_BPF
    );

#ifdef __cplusplus
}
#endif

#endif