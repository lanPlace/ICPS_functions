import ctypes as ct
import numpy as np
from pathlib import Path

# Load compiled C++ library
ROOT = Path(__file__).resolve().parent.parent
DLL_PATH = ROOT / "build-native" / "Debug" / "ICPSFunctions.dll"

if not DLL_PATH.is_file():
    raise FileNotFoundError(f"DLL not found: {DLL_PATH}")

lib = ct.CDLL(str(DLL_PATH))

print("ICPSFunctions.dll loaded successfully")

# Data types
int32 = ct.c_int32
double = ct.c_double

int16_array = np.ctypeslib.ndpointer(
    dtype=np.int16,
    flags="C_CONTIGUOUS"
)

double_array = np.ctypeslib.ndpointer(
    dtype=np.float64,
    flags="C_CONTIGUOUS"
)

# Raw ADC to voltage
lib.calculateVoltage.argtypes = [
    int16_array,
    int32,
    int32,
    double,
    double_array
]
lib.calculateVoltage.restype = int32

# Voltage to pressure
lib.calculatePressure.argtypes = [
    double_array,
    double,
    double,
    double,
    int32,
    int32,
    double_array
]
lib.calculatePressure.restype = int32

# Apparent heat release rate
lib.calculateAHRR.argtypes = [
    double_array,
    double_array,
    double,
    double_array
]
lib.calculateAHRR.restype = int32

# Combustion analysis
lib.combustionAnalysis.argtypes = [
    double_array,
    double_array,
    double_array,
    double,
    double,
    double,
    double_array,
    double_array,
    double_array,
    double_array,
    double_array,
    double_array
]
lib.combustionAnalysis.restype = int32