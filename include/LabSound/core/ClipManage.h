//
// Created by 乔迁 on 2023/11/2.
//

#ifndef LABSOUND_CLIPMANAGE_H
#define LABSOUND_CLIPMANAGE_H

#include "LabSound/core/SubGraphManage.h"
#include "LabSound/core/SampledAudioNode.h"

namespace lab{

class ClipManage : public SubGraphManage
{
public:
    ClipManage(AudioContext & ac, std::string clipId);
    ~ClipManage() = default;

    std::string getClipId(){return m_clipId;}
    std::string getFilePath(){return m_filePath;}

    int setFilePath(ContextRenderLock& l, const std::string path, float offSet = 0);

    int addEffect(ContextRenderLock& l, AudioNode& pre, AudioNode& post);

    void updateClipSchedule(float when, float activeStart = 0, float activeEnd = -1);


private:
    std::string m_clipId = "";
    std::string  m_filePath = "";
    std::shared_ptr<SampledAudioNode> m_SampleAudioNode = nullptr;
    std::shared_ptr<GainNode> m_clipGainNode = nullptr;
};

}


#endif  // LABSOUND_CLIPMANAGE_H