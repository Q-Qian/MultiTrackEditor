//
// Created by 乔迁 on 2023/12/15.
//
#include "LabSound/core/SoundTouchNode.h"
#include "LabSound/core/AudioBus.h"
#include "soundtouch/include/SoundTouch.h"
#include "LabSound/core/AudioSetting.h"

namespace lab{

static AudioSettingDescriptor s_stSettings[] = {
    {"time_scale", "SPEED", SettingType::Float},
    {"note_diff", "NOTE", SettingType::Float},
    nullptr};

AudioNodeDescriptor* SoundTouchNode::desc(){
    static AudioNodeDescriptor d {nullptr, s_stSettings, 2};
    return &d;
}

class SoundTouchNode::SoundTouchProcess : public AudioProcessor{
    friend class SoundTouchNode;

public:
    SoundTouchProcess(lab::AudioContext& ac,SoundTouchNode* self):AudioProcessor(){
        for (int i = 0; i < self->channelCount(); ++i){
            auto soundTouchProcess = new soundtouch::SoundTouch();
            soundTouchProcess->setSampleRate(ac.sampleRate());
            soundTouchProcess->setChannels(1);
            soundTouchProcess->setTempo(1.0);
            soundTouchProcess->setPitch(1.0);
            soundTouchProcess->setSetting(SETTING_USE_QUICKSEEK, 1);
            soundTouchProcess->setSetting(SETTING_USE_AA_FILTER, 0);
            m_soundTouchProcesses.emplace_back(soundTouchProcess);
        }
    };

    ~SoundTouchProcess(){};

    virtual void initialize() override {}
    virtual void uninitialize() override {}

    virtual void process(ContextRenderLock & r,  const lab::AudioBus * sourceBus, lab::AudioBus * destinationBus, int framesToProcess) override{
        if (!destinationBus->numberOfChannels())
            return;
        for (int i = 0; i < destinationBus->numberOfChannels(); ++i){
            m_soundTouchProcesses[i]->putSamples(sourceBus->channel(i)->data(), framesToProcess);
            int ret = m_soundTouchProcesses[i]->receiveSamples(destinationBus->channel(i)->mutableData(), framesToProcess);
        }
    }

    void setTimeScale(float timeScale){
        for (auto soundTouch : m_soundTouchProcesses)
            soundTouch->setTempo(timeScale);
    };

    void setFreqScale(float freqScale){
        for (auto soundTouch : m_soundTouchProcesses)
            soundTouch->setPitch(freqScale);
    }

    virtual void reset() override {}
    virtual double tailTime(ContextRenderLock & r) const override { return 0; }
    virtual double latencyTime(ContextRenderLock & r) const override { return 0; }//TODO: latency time unsure

    std::shared_ptr<AudioSetting> m_timeScale;
    std::shared_ptr<AudioSetting> m_noteDiff;

    std::vector<std::shared_ptr<soundtouch::SoundTouch>> m_soundTouchProcesses;
};

SoundTouchNode::SoundTouchNode(lab::AudioContext& ac): AudioBasicProcessorNode(ac, *desc()){
    soundtouch_impl = new SoundTouchProcess(ac, this);
    m_processor.reset(soundtouch_impl);
    soundtouch_impl->m_timeScale = setting("time_scale");
    soundtouch_impl->m_noteDiff = setting("note_diff");

    soundtouch_impl->m_timeScale->setFloat(1.0);
    soundtouch_impl->m_timeScale->setValueChanged(
        [this](){
            soundtouch_impl->setTimeScale(soundtouch_impl->m_timeScale->valueFloat());}
        );

    soundtouch_impl->m_noteDiff->setFloat(1.0);
    soundtouch_impl->m_noteDiff->setValueChanged(
        [this](){
            soundtouch_impl->setFreqScale(powf(2.0, float((soundtouch_impl->m_noteDiff->valueFloat() / 12.0))));}
        );
    initialize();
}

SoundTouchNode::~SoundTouchNode(){
    if (isInitialized()) uninitialize();
}

std::shared_ptr<AudioSetting> SoundTouchNode::timeScale()
{
    return soundtouch_impl->m_timeScale;
}

std::shared_ptr<AudioSetting> SoundTouchNode::noteDiff()
{
    return soundtouch_impl->m_noteDiff;
}
}