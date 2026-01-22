//
// Created by 乔迁 on 2023/12/15.
//

#ifndef LABSOUND_SOUNDTOUCHNODE_H
#define LABSOUND_SOUNDTOUCHNODE_H

#include "LabSound/core/AudioBasicProcessorNode.h"

namespace lab{

class SoundTouchNode : public AudioBasicProcessorNode{
    class SoundTouchProcess;
    SoundTouchProcess* soundtouch_impl;

public:
    SoundTouchNode(AudioContext& ac);
    virtual ~SoundTouchNode();

    static const char* static_name() { return "SoundTouch"; }
    virtual const char* name() const override { return static_name(); }
    static AudioNodeDescriptor * desc();

    std::shared_ptr<AudioSetting> timeScale();
    std::shared_ptr<AudioSetting> noteDiff();
    std::shared_ptr<AudioSetting> channel();
};

}

#endif  // LABSOUND_SOUNDTOUCHNODE_H
