//
// Created by 乔迁 on 2023/12/6.
//
#include "internal/Volume.h"
#include <math.h>

namespace lab{

VolumeAnalysis::VolumeAnalysis(double maxAmplitude)
{
    m_maxSampleValue = maxAmplitude;
    m_rct = 190;
}

double VolumeAnalysis::computeDb(float *inBuffer, int nSamples)
{
    double tmpSample;
    double DbSum;

    for (int i = 0; i < nSamples; i++){
        tmpSample = inBuffer[i];
        double envSample = _EnvFull(tmpSample);
        double db = _Linear2Db(envSample);
        DbSum += db;
    }
    m_currentDb = DbSum / nSamples;
    return m_currentDb;
}

double VolumeAnalysis::_Db2Linear(double db)
{
    if (db > 0) {
        db = 0;
    }
    if (db == -90) {
        return 0;
    }
    return pow(10, db / 20);
}

double VolumeAnalysis::_Linear2Db(double sample)
{
    double ampRate = fabs(sample) / m_maxSampleValue;
    if (ampRate < 0.00003) {
        return -90;
    }
    return 20 * log10(ampRate);
}

double VolumeAnalysis::_EnvFull(double in)
{
    double abs_in;
    abs_in = fabs(in);
    double out;
    if (abs_in > m_old) {
        m_old = abs_in;
        out = m_old;
    } else {
        m_old *= m_rct / (m_rct + 1);
        out = m_old;
    }
    return out;
}

}