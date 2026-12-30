#ifndef ICPS_FUNCTIONS_H
#define ICPS_FUNCTIONS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

    int32_t calculateVoltage(
        const int16_t* raw_data,
        int32_t rows,
        int32_t cols,
        double correctedRawScale, 
        double* volts);

    int32_t calculatePressure(
        const double* volts,
        const double IMAP,
        const double sensorScale,
        const double sensorOffset,
        int32_t rows,
        int32_t cols,
        double* pressure
    );

    int32_t calculateAHRR(
        const double* pressure,
        const double* volume,
        double* ahrr
    );

    int32_t combustionAnalysis(
        const double* ahrr[7200*8], 
        double fc_LPF,
        double fc_low_BPF, 
        double fc_high_BPF, 
        double* ca10[8], 
        double* ca50[8], 
        double* ca90[8],
        double* mprr[8], 
        double* kri[8], 
        double* pcp[8]);

#ifdef __cplusplus
}
#endif

#endif