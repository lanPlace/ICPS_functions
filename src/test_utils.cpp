#include "test_utils.h"
#include <fstream>
#include <string>


bool readCSV(const char* filename, double* data, int rows, int cols)
{
    std::ifstream file(filename);

    if (!file.is_open())
        return false;

    std::string line;

    for (int row = 0; row < rows; row++)
    {
        if (!std::getline(file, line))
            return false;

        std::istringstream stream(line);
        std::string value;

        for (int col = 0; col < cols; col++)
        {
            if (!std::getline(stream, value, ','))
                return false;

            data[row * cols + col] = std::stod(value);
        }
    }

    return true;
}

bool writeCSV(const char* filename, const double* data, int rows, int cols)
{
    std::ofstream file(filename);

    if (!file.is_open())
        return false;
    // for every row, write each column and then add a comma
    for (int row = 0; row < rows; row++)
    {
        for (int col = 0; col < cols; col++)
        {
            if (col > 0)
                file << ",";

            file << data[row * cols + col];
        }
        // Since we reached the end of columns, add a newline character to the end of the row
        file << "\n";
    }

    return true;
}
