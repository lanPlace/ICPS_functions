#ifndef ICPS_METRICS_H
#define ICPS_METRICS_H

struct combustionMetrics {
    double pressure[7200 * 8];
    double volume[7200 * 8];
    double ahrr[7200 * 8];

    double CA10[8];
    double CA20[8];
    double CA50[8];
    double CA70[8];
    double CA90[8];
    double KRI[8];
    double PCP[8];
    double MPRR[8];
};

#endif // ICPS_METRICS_H