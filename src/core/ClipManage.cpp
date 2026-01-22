//
// Created by 乔迁 on 2023/11/10.
//

#include "LabSound/core/ClipManage.h"
#include "LabSound/extended/AudioFileReader.h"


namespace lab{

inline std::shared_ptr<AudioBus> MakeBusFromSampleFile(std::string path)
{
    std::shared_ptr<AudioBus> bus = MakeBusFromFile(path, false);
    if (!bus)
        LOG_ERROR("load file %s failed", path.c_str());

    return bus;
}


ClipManage::ClipManage(AudioContext & ac, std::string clipId): SubGraphManage(ac)
{
    m_clipId = clipId;
    m_SampleAudioNode = std::make_shared<SampledAudioNode>(ac);
    m_clipGainNode = std::make_shared<GainNode>(ac);
    m_frontNode = m_SampleAudioNode;
    m_rearNode = m_clipGainNode;
    ac.connect(m_clipGainNode, m_SampleAudioNode);
}

int ClipManage::setFilePath(ContextRenderLock& l, const std::string path, float offSet)
{
    m_filePath = path;
    if (m_SampleAudioNode){
        auto musicClip = MakeBusFromSampleFile(path);
        m_SampleAudioNode->setBus(l, musicClip);
        updateClipSchedule(offSet);
        return 0;
    }else{
        return -1;
    }
}

int ClipManage::addEffect(ContextRenderLock& l, lab::AudioNode& pre, lab::AudioNode& post)
{
    return 0;
}

void ClipManage::updateClipSchedule(float when, float activeStart, float activeEnd)
{
    if (m_SampleAudioNode){
        m_SampleAudioNode->schedule(0.0, -2);
        if (activeStart != 0 && activeEnd != -1){
            m_SampleAudioNode->start(when, activeStart, activeEnd);
        }
        m_SampleAudioNode->start(when);
    }
}


}