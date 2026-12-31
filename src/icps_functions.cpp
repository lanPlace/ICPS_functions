/*
cmake -S . -B build -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/ni-nilrt-toolchain.cmake"
cmake --build build
scp "./build/bin/libICPSFunctions.so" "admin@172.22.11.2:/home/admin/icps_functions.so"
*/
#include "icps_functions.h"
#include <stdint.h>
#include <math.h>

//------------------------------------------------------------------------------------------
//                                 Function Declarations
void burnFractions(
    const double ahrr_LPF[7200*8], 
    double *Q_total, 
    double *ca10, 
    double *ca50, 
    double *ca90);

void lowpass(
    const double* ahrr, 
    double* ahrr_lpf, 
    const double fc);

void bandpass(
    const double* ahrr, 
    double* ahrr_bpf,
    const double fc_low, 
    const double fc_high);

//------------------------------------------------------------------------------------------
//                       Converting Raw Integers to Voltage
//                       calculate_Voltage()
//------------------------------------------------------------------------------------------
    extern "C" int32_t calculateVoltage(
        const int16_t* raw_data,
        int32_t rows,
        int32_t cols,
        double correctedRawScale, 
        double* volts)
    {
        if (!raw_data || !volts || rows != 7200 || cols != 8)
            return -1;

        for (int32_t i = 0; i < rows * cols; i++)
        {
            volts[i] = (raw_data[i] * 5.0) / (correctedRawScale);
        }

        return 0;
    }
//------------------------------------------------------------------------------------------
//                       Converting Raw Integers to Voltage
//------------------------------------------------------------------------------------------
    extern "C" int32_t calculatePressure(const double* volts, const double IMAP, const double sensorScale,
        const double sensorOffset, int32_t rows, int32_t cols, double* pressure)
        {
            //Validate the inputs and sizes of the arrays
            if (!volts || !pressure || rows != 7200 || cols != 8)
            {
                return -1; //Failed return
            }
            //Calculate pressure values based on the scaling BEFORE pegging
            for (int32_t i = 0; i < (rows*cols); i++)
            {
                pressure[i] = (volts[i] * sensorScale) + sensorOffset;
            }
            //determine the pegging pressure for EACH cylinder
            for (int32_t cyl = 0; cyl < 8; cyl++)
            {
                int32_t TDC = cyl * 900; //TDC happens every 90 degrees...
                double pressureSum = 0;
                double peggingPressure = 0; 
                // We'll average 5 degrees.
                // Our data is sampled at 0.1 degrees -> 50 samples.
                for (int32_t sample = 0; sample < 50; sample++) 
                {
                    int32_t idx = TDC - 1800 - (sample + 50); //ex: Cyl 1 -> [-100 : -50]
                    //Wrap around if index is negative (Cyl 1 -> [-100 : -50] -> [7100 : 7150])
                    if (idx < 0) idx += (rows); 
                    //7100 * 8 = 56800, 7101 * 8 = 56808, ... 7150 * 8 = 57200
                    pressureSum += pressure[idx*cols + cyl]; //Scaled indexes
                }
                peggingPressure = pressureSum / 50;

                //Now we'll peg the pressure values to the pegging pressure
                for (int32_t angle = 0; angle < (rows); angle++)
                {
                    pressure[angle*cols + cyl] += (IMAP - peggingPressure);
                }
            }
            return 0; //Successful return
        }

//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------
//                             Heat Release Calculation
//   inputs: (press[7200x8], vol[7200x8])       outputs: (AHRR[7200x8])
//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------
extern "C" int32_t calculateAHRR(
    const double* pressure,
    const double* volume,
    const double gamma,
    double* ahrr
){
    if (!pressure || !volume || !ahrr)
    {
        return -1;
    }

    if (gamma <= 1.0)
    {
        return -2;
    }

    const double dTheta = 0.1;

    const double C1 = gamma/(gamma - 1.0);
    const double C2 = 1.0/(gamma - 1.0);

    for (int32_t angle = 0; angle < 7200; angle++)
    {
        int32_t prev_angle = angle - 1;

        if (prev_angle < 0)
        {
            prev_angle += 7200;
        }

        for (int32_t cyl = 0; cyl < 8; cyl++)
        {
            int32_t idx = angle*8 + cyl;
            int32_t prev_idx = prev_angle*8 + cyl;

            double dP = (pressure[idx]
                - pressure[prev_idx])/dTheta;

            double dV = (volume[idx]
                - volume[prev_idx])/dTheta;

            ahrr[idx] = C1*pressure[idx]*dV
                      + C2*volume[idx]*dP;
        }
    }

    return 0;
}

//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------
//                        Formal Analysis of Combustion Metrics
//          inputs: (AHRR[7200x8], wc[3])              outputs: (CA10-90, KRI, PCP, MPRR)
//------------------------------------------------------------------------------------------
    extern "C" int32_t combustionAnalysis
    (const double* ahrr, 
        double* ahrr_LPF,
        double* ahrr_BPF,
        double fc_LPF,
        double fc_low_BPF, 
        double fc_high_BPF, 
        double* ca10, 
        double* ca50, 
        double* ca90,
        double* mprr, 
        double* kri, 
        double* pcp)
        {
            //validate the pointers exist and are not null
            if (!ahrr || !ahrr_LPF || !ahrr_BPF ||
            !ca10 || !ca50 || !ca90 ||
            !mprr || !kri || !pcp)
                {
                    return -1;
                }
            //sum the heat release for each cylinder
            double Q_total[8] = {0};
            lowpass(ahrr, ahrr_LPF, fc_LPF);
            burnFractions(ahrr_LPF, Q_total, ca10, ca50, ca90);
            //Calculate total heat release, burn durations, and perform
            //filtering for both BPF and LPF
            //calculate MPRR, KRI, and PCP for each cylinder
            return 0;
        }


//*****************************************************************************************//
//*****************************************************************************************//

//                                      Low Pass Filter
//------------------------------------------------------------------------------------------
void lowpass(const double* ahrr, double* ahrr_lpf, const double fc)
{
    const double f_sample = 1800.0 * 60.0; // fs = (7200 * RPM)/120
    //H(single) = alpha / (1-(1-alpha)z^-1) ---->   alpha / (1-(1-alpha)e^-jw) 
    //|H(single)| = alpha / sqrt(alpha^2 + 4(1-alpha)*sin^2(w/2))
    //|H(combined)| = |(H(single)|^2
    //cutoff happens at 1/sqrt(2)
    //set |H(combined)| = 1/sqrt(2)
    //solve for alpha
    const double t = 2.0 * sin(3.14159265 * fc / f_sample)
                    / sqrt(sqrt(2.0) - 1.0); 
    const double alpha = (2.0 * t) / (sqrt(t * t + 4.0) + t);

    for (int32_t cyl = 0; cyl < 8; ++cyl)
    {
        // Initialize forward pass
        ahrr_lpf[cyl] = ahrr[cyl];

        // Forward pass
        for (int32_t angle = 1; angle < 7200; ++angle)
        {
            const int32_t i = angle * 8 + cyl;

            ahrr_lpf[i] = alpha * ahrr[i]
                        + (1.0 - alpha) * ahrr_lpf[i - 8];
        }

        // Backward pass (in-place)
        for (int32_t angle = 7198; angle >= 0; --angle)
        {
            const int32_t i = angle * 8 + cyl;

            ahrr_lpf[i] = alpha * ahrr_lpf[i]
                        + (1.0 - alpha) * ahrr_lpf[i + 8];
        }
    }
}

//                                     Bandpass Filter
//------------------------------------------------------------------------------------------
void bandpass(const double* ahrr, double* ahrr_bpf,
              const double fc_low, const double fc_high)
{
    const double f_sample = 1800.0 * 60.0;
    const double pi = 3.14159265358979;

    // Prewarp cutoff frequencies for bilinear transform
    const double w_low  = tan(pi * fc_low / f_sample);
    const double w_high = tan(pi * fc_high / f_sample);

    // Center frequency squared
    const double w0_squared = w_low * w_high;

    // Bandwidth compensated for forward-backward filtering
    const double B = (w_high - w_low) / sqrt(sqrt(2.0) - 1.0);

    // Biquad coefficients
    const double a0 = 1.0 + B + w0_squared;
    const double b0 = B / a0;
    const double a1 = 2.0 * (w0_squared - 1.0) / a0;
    const double a2 = (1.0 - B + w0_squared) / a0;

    for (int32_t cyl = 0; cyl < 8; ++cyl)
    {
        // Initialize forward pass
        double x1 = ahrr[cyl];
        double x2 = ahrr[cyl];
        double y1 = 0.0;
        double y2 = 0.0;

        // Forward pass
        for (int32_t angle = 0; angle < 7200; ++angle)
        {
            const int32_t i = angle * 8 + cyl;

            const double x0 = ahrr[i];
            const double y0 = b0 * (x0 - x2)
                            - a1 * y1
                            - a2 * y2;

            ahrr_bpf[i] = y0;

            x2 = x1;
            x1 = x0;
            y2 = y1;
            y1 = y0;
        }

        // Initialize backward pass
        x1 = ahrr_bpf[7199 * 8 + cyl];
        x2 = x1;
        y1 = 0.0;
        y2 = 0.0;

        // Backward pass (in-place)
        for (int32_t angle = 7199; angle >= 0; --angle)
        {
            const int32_t i = angle * 8 + cyl;

            const double x0 = ahrr_bpf[i];
            const double y0 = b0 * (x0 - x2)
                            - a1 * y1
                            - a2 * y2;

            ahrr_bpf[i] = y0;

            x2 = x1;
            x1 = x0;
            y2 = y1;
            y1 = y0;
        }
    }
}

//                                   Burn Fraction Search
//------------------------------------------------------------------------------------------
void burnFractions(
    const double ahrr_LPF[7200*8], 
    double *Q_total, 
    double *ca10, 
    double *ca50, 
    double *ca90)
    {
        double Q_search[8] = {0};
            for (int32_t cyl = 0; cyl < 8; cyl++)
            {
                //flags to make the search stop
                bool ca10_found = false;
                bool ca50_found = false;
                bool ca90_found = false;
                for (int32_t angle = 0; angle < 7200; angle++)
                {
                    Q_total[cyl] += ahrr_LPF[angle*8 + cyl];
                }
                // Binary search for CA10-90
                for (int32_t angle = 0; angle < 7200; angle++)
                {
                    Q_search[cyl] += ahrr_LPF[angle*8 + cyl];
                    if ((Q_search[cyl] > 0.1*Q_total[cyl]) && (ca10_found == false))
                    {
                        ca10[cyl] = angle;
                        ca10_found = true;
                    };
                    if ((Q_search[cyl] > 0.5*Q_total[cyl]) && (ca50_found == false))
                    {
                        ca50[cyl] = angle;
                        ca50_found = true;
                    }
                    if ((Q_search[cyl] > 0.9*Q_total[cyl]) && (ca90_found == false))
                    {
                        ca90[cyl] = angle;
                        ca90_found = true;
                    }
                }           
            }
}

//                                   Burn Fraction Search
//------------------------------------------------------------------------------------------
