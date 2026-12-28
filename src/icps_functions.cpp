#include "icps_functions.h"

//------------------------------------------------------------------------------------------
//                       Pressure Sensor Conversion & Scaling
//------------------------------------------------------------------------------------------
    extern "C" int32_t calculate_Voltage(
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

    extern "C" int32_t calculate_Pressure(const double* volts, const double IMAP, const double sensorScale,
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
                    int32_t idx = (TDC - (sample + 50)); //ex: Cyl 1 -> [-100 : -50]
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
    extern "C" int32_t calculate_AHRR(
        const double* pressure,
        const double* volume,
        double* ahrr
    );   

//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------
//                        Formal Analysis of Combustion Metrics
//          inputs: (AHRR[7200x8], wc[3])              outputs: (CA10-90, KRI, PCP, MPRR)
//------------------------------------------------------------------------------------------
    extern "C" int32_t combustion_analysis(const double* ahrr, double wc_LPF, 
        double wc_low_BPF, double wc_high_BPF);
//------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------