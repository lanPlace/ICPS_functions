import numpy as np
from icps_bindings import lib


def test_calculateVoltage():
    raw = np.full((7200, 8), 16384, dtype=np.int16)
    volts = np.zeros((7200, 8), dtype=np.float64)

    status = lib.calculateVoltage(
        raw, 7200, 8, 32768.0, volts
    )

    assert status == 0
    np.testing.assert_allclose(volts, 2.5)

def test_calculatePressure():
    volts = np.full((7200, 8), 2.5, dtype=np.float64)
    pressure = np.zeros((7200, 8), dtype=np.float64)
    IMAP = 101325.0;
    sensorScale = 202650;
    sensorOffset = 0.0;


    status = lib.calculatePressure(volts, IMAP, sensorScale,
        sensorOffset, 7200, 8, pressure)

    assert status == 0
    np.testing.assert_allclose(pressure, 101325.0)

