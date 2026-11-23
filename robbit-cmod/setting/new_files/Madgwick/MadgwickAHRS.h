/*
 * Madgwick IMU filter wrapper for robbit.
 *
 * AHRS algorithm adapted from xioTechnologies/Fusion (FusionAhrs.c), by
 * Seb Madgwick / x-io Technologies Limited.
 * Copyright (c) 2021 x-io Technologies Limited
 * Released under the MIT license. See License.md in this directory.
 */
#ifndef MADGWICK_AHRS_H
#define MADGWICK_AHRS_H

#include <math.h>

class Madgwick {
private:
    float q0;
    float q1;
    float q2;
    float q3;
    float invSampleFreq;
    float gain;
    float rampedGain;
    float rampedGainStep;
    char startup;

    static void normalizeVec3(float *a, float *b, float *c);
    static void normalizeQuat(float *a, float *b, float *c, float *d);

public:
    Madgwick();
    void begin(float sampleFrequency);
    void updateIMU(float gx, float gy, float gz, float ax, float ay, float az);

    float getRoll();
};

#endif
