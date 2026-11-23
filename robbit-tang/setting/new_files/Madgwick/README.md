# Madgwick Filter Wrapper

This directory contains the robbit C++ wrapper for the AHRS algorithm from
the MIT-licensed `xioTechnologies/Fusion` library (`FusionAhrs.c`).

The public API intentionally matches the previous `MadgwickAHRS` class used
by robbit:

- `begin(sampleFrequency)`
- `updateIMU(gx, gy, gz, ax, ay, az)`
- `getRoll()`

Only the gyroscope + accelerometer (no magnetometer), NWU-convention,
roll-only path that robbit actually uses is implemented, so the firmware
fits the 16 KiB instruction memory. The acceleration/magnetic-rejection
recovery state machine, alternate earth-axis conventions, and the
pitch/yaw/quaternion getters from upstream `FusionAhrs.c` are not ported.
