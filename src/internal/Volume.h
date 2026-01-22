//
// Created by 乔迁 on 2023/12/6.
//

#ifndef LABSOUND_VOLUMECACULATE_H
#define LABSOUND_VOLUMECACULATE_H

#include <functional>

namespace lab{

class VolumeAnalysis
{
public:
    VolumeAnalysis(double maxAmplitude);
    ~VolumeAnalysis() = default;

    double computeDb(float *inBuffer, int nSamples);

    float getCurrentDb(){return m_currentDb;}

private:
    double _Db2Linear(double db);

    double _Linear2Db(double sample);

    double _EnvFull(double in);


    double m_currentDb = -90.f;
    double m_maxSampleValue = 1;
    double m_rct = 0;
    double m_old = 0;
};


}



#endif  // LABSOUND_VOLUMECACULATE_H
