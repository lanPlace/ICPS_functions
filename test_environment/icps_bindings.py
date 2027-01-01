#This file will call a compiled .dll in the same manner
#which the crio calls it's .so linux files.
#Build below with
#cmake --build build
#cmake --build build-native --config Debug
#cd C:\SP27\ICPS_FeedbackController\ICPS_Functions_embedded\ICPS_functions
#.\.venv\Scripts\python.exe .\test_environment\icps_bindings.py

import ctypes
import numpy as np
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent

DLL_PATH = ROOT / "build-native" / "Debug" / "ICPSFunctions.dll"
print(ROOT)
print(DLL_PATH)
print(DLL_PATH.exists())

# Load compiled C++ library
lib = ctypes.CDLL(str(DLL_PATH))

print("Library loaded successfully")

import ctypes as ct
import numpy as np
from pathlib import Path


# Load compiled C++ library
ROOT = Path(__file__).resolve().parent.parent
DLL_PATH = ROOT / "build-native" / "Debug" / "ICPSFunctions.dll"

lib = ct.CDLL(str(DLL_PATH))


# Data types
int32 = ct.c_int32
double = ct.c_double

int16_array = np.ctypeslib.ndpointer(
    dtype=np.int16, flags="C_CONTIGUOUS"
)

double_array = np.ctypeslib.ndpointer(
    dtype=np.float64, flags="C_CONTIGUOUS"
)


# Raw ADC to voltage
lib.calculateVoltage.argtypes = [
    int16_array,    # raw_data
    int32,          # rows
    int32,          # cols
    double,         # correctedRawScale
    double_array    # volts
]
lib.calculateVoltage.restype = int32


# Voltage to pressure
lib.calculatePressure.argtypes = [
    double_array,   # volts
    double,         # IMAP
    double,         # sensorScale
    double,         # sensorOffset
    int32,          # rows
    int32,          # cols
    double_array    # pressure
]
lib.calculatePressure.restype = int32


# Apparent heat release rate
lib.calculateAHRR.argtypes = [
    double_array,   # pressure
    double_array,   # volume
    double,         # gamma
    double_array    # ahrr
]
lib.calculateAHRR.restype = int32


# Combustion analysis
lib.combustionAnalysis.argtypes = [
    double_array,   # ahrr
    double_array,   # ahrr_LPF
    double_array,   # ahrr_BPF
    double,         # fc_LPF
    double,         # fc_low_BPF
    double,         # fc_high_BPF
    double_array,   # ca10
    double_array,   # ca50
    double_array,   # ca90
    double_array,   # mprr
    double_array,   # kri
    double_array    # pcp
]
lib.combustionAnalysis.restype = int32