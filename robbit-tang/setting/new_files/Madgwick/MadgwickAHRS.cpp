/*
 * Madgwick IMU filter wrapper for robbit.
 *
 * AHRS algorithm adapted from xioTechnologies/Fusion (FusionAhrs.c), by
 * Seb Madgwick / x-io Technologies Limited.
 * Copyright (c) 2021 x-io Technologies Limited
 * Released under the MIT license. See License.md in this directory.
 *
 * Only the gyroscope + accelerometer, NWU-convention, roll-only path is
 * ported here so the firmware fits robbit's 16 KiB instruction memory.
 * The magnetometer fusion, acceleration/magnetic-rejection recovery state
 * machine, alternate earth-axis conventions, and the pitch/yaw/quaternion
 * getters from upstream FusionAhrs.c are intentionally left out, since
 * robbit only ever reads back roll.
 */

#include "MadgwickAHRS.h"

#define MADGWICK_PI 3.14159265358979f
#define RAD_TO_DEG (180.0f / MADGWICK_PI)
#define DEFAULT_SAMPLE_FREQ 512.0f
#define DEFAULT_GAIN 0.5f
#define STARTUP_GAIN 10.0f
#define STARTUP_PERIOD 3.0f

Madgwick::Madgwick()
{
    q0 = 1.0f;
    q1 = 0.0f;
    q2 = 0.0f;
    q3 = 0.0f;
    invSampleFreq = 1.0f / DEFAULT_SAMPLE_FREQ;
    gain = DEFAULT_GAIN;
    rampedGain = STARTUP_GAIN;
    rampedGainStep = (STARTUP_GAIN - DEFAULT_GAIN) / STARTUP_PERIOD;
    startup = 1;
}

void Madgwick::begin(float sampleFrequency)
{
    if (sampleFrequency > 0.0f) {
        invSampleFreq = 1.0f / sampleFrequency;
    }
}

void Madgwick::normalizeVec3(float *a, float *b, float *c)
{
    float norm = sqrtf(*a * *a + *b * *b + *c * *c);
    if (norm == 0.0f) {
        return;
    }

    *a /= norm;
    *b /= norm;
    *c /= norm;
}

void Madgwick::normalizeQuat(float *a, float *b, float *c, float *d)
{
    float norm = sqrtf(*a * *a + *b * *b + *c * *c + *d * *d);
    if (norm == 0.0f) {
        return;
    }

    *a /= norm;
    *b /= norm;
    *c /= norm;
    *d /= norm;
}

void Madgwick::updateIMU(float gx, float gy, float gz, float ax, float ay, float az)
{
    // Ramp down the feedback gain during startup, as in Fusion's AHRS,
    // for faster initial convergence of the quaternion estimate.
    if (startup) {
        rampedGain -= rampedGainStep * invSampleFreq;
        if (rampedGain < gain) {
            rampedGain = gain;
            startup = 0;
        }
    }

    // Direction of gravity indicated by the current quaternion, scaled by 0.5
    // (third column of the transposed rotation matrix, NWU convention).
    float halfGravX = q1 * q3 - q0 * q2;
    float halfGravY = q2 * q3 + q0 * q1;
    float halfGravZ = q0 * q0 - 0.5f + q3 * q3;

    float halfFbX = 0.0f;
    float halfFbY = 0.0f;
    float halfFbZ = 0.0f;
    if (!((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f))) {
        normalizeVec3(&ax, &ay, &az);

        // Feedback is the cross product of the measured and reference
        // gravity directions; its magnitude already approximates the
        // (small-angle) attitude error.
        halfFbX = ay * halfGravZ - az * halfGravY;
        halfFbY = az * halfGravX - ax * halfGravZ;
        halfFbZ = ax * halfGravY - ay * halfGravX;

        // Normalise the feedback when the error exceeds 90 degrees, so it
        // keeps pointing the right way instead of shrinking towards zero.
        if ((ax * halfGravX + ay * halfGravY + az * halfGravZ) < 0.0f) {
            normalizeVec3(&halfFbX, &halfFbY, &halfFbZ);
        }
    }

    // Convert gyroscope to radians per second, scaled by 0.5, then apply feedback
    float halfGyroX = gx * (MADGWICK_PI / 360.0f) + rampedGain * halfFbX;
    float halfGyroY = gy * (MADGWICK_PI / 360.0f) + rampedGain * halfFbY;
    float halfGyroZ = gz * (MADGWICK_PI / 360.0f) + rampedGain * halfFbZ;

    // Integrate rate of change of quaternion
    float qDot0 = (-q1 * halfGyroX - q2 * halfGyroY - q3 * halfGyroZ) * invSampleFreq;
    float qDot1 = ( q0 * halfGyroX + q2 * halfGyroZ - q3 * halfGyroY) * invSampleFreq;
    float qDot2 = ( q0 * halfGyroY - q1 * halfGyroZ + q3 * halfGyroX) * invSampleFreq;
    float qDot3 = ( q0 * halfGyroZ + q1 * halfGyroY - q2 * halfGyroX) * invSampleFreq;

    q0 += qDot0;
    q1 += qDot1;
    q2 += qDot2;
    q3 += qDot3;

    normalizeQuat(&q0, &q1, &q2, &q3);
}

float Madgwick::getRoll()
{
    return atan2f(q2 * q3 + q0 * q1, q0 * q0 + q3 * q3 - 0.5f) * RAD_TO_DEG;
}
