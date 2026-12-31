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