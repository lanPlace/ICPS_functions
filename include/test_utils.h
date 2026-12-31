#ifndef TEST_UTILS_H
#define TEST_UTILS_H

// Function declarations for CSV reading functionality
bool readCSV(const char* filename, double** data, int* rows, int* cols);
bool writeCSV(const char* filename, const double* data, int rows, int cols);

#endif // TEST_UTILS_H