//
// Created by 乔迁 on 2024/2/20.
//

#include <queue>
#include <set>
#include "LabSound/core/NBandEQNode.h"
#include "internal/Biquad.h"
#include "LabSound/core/AudioSetting.h"
#include "LabSound/core/AudioParam.h"

namespace lab {


static char const * const s_filter_types[FilterType::_FilterTypeCount + 1] = {
    "None","Low Pass", "High Pass", "Band Pass", "Low Shelf", "High Shelf", "Peaking", "Notch", "All Pass", nullptr};

static AudioParamDescriptor s_nbParams[] = {
    {"frequency_0", "FREQ0", 350.0, 10.0, 22500.0},
    {"Q_0", "Q0   ", 1.0, 0.0001, 1000.0},
    {"gain_0", "GAIN0", 0.0, -40.0, 40.0},
    {"detune_0", "DTUN0", 0.0, -4800.0, 4800.0},
    {"frequency_1", "FREQ1", 350.0, 10.0, 22500.0},
    {"Q_1", "Q1   ", 1.0, 0.0001, 1000.0},
    {"gain_1", "GAIN1", 0.0, -40.0, 40.0},
    {"detune_1", "DTUN1", 0.0, -4800.0, 4800.0},
    {"frequency_2", "FREQ2", 350.0, 10.0, 22500.0},
    {"Q_2", "Q2   ", 1.0, 0.0001, 1000.0},
    {"gain_2", "GAIN2", 0.0, -40.0, 40.0},
    {"detune_2", "DTUN2", 0.0, -4800.0, 4800.0},
    {"frequency_3", "FREQ3", 350.0, 10.0, 22500.0},
    {"Q_3", "Q3   ", 1.0, 0.0001, 1000.0},
    {"gain_3", "GAIN3", 0.0, -40.0, 40.0},
    {"detune_3", "DTUN3", 0.0, -4800.0, 4800.0},
    {"frequency_4", "FREQ4", 350.0, 10.0, 22500.0},
    {"Q_4", "Q4   ", 1.0, 0.0001, 1000.0},
    {"gain_4", "GAIN4", 0.0, -40.0, 40.0},
    {"detune_4", "DTUN4", 0.0, -4800.0, 4800.0},
    {"frequency_5", "FREQ5", 350.0, 10.0, 22500.0},
    {"Q_5", "Q5   ", 1.0, 0.0001, 1000.0},
    {"gain_5", "GAIN5", 0.0, -40.0, 40.0},
    {"detune_5", "DTUN5", 0.0, -4800.0, 4800.0},
    {"frequency_6", "FREQ6", 350.0, 10.0, 22500.0},
    {"Q_6", "Q6   ", 1.0, 0.0001, 1000.0},
    {"gain_6", "GAIN6", 0.0, -40.0, 40.0},
    {"detune_6", "DTUN6", 0.0, -4800.0, 4800.0},
    {"frequency_7", "FREQ7", 350.0, 10.0, 22500.0},
    {"Q_7", "Q7   ", 1.0, 0.0001, 1000.0},
    {"gain_7", "GAIN7", 0.0, -40.0, 40.0},
    {"detune_7", "DTUN7", 0.0, -4800.0, 4800.0},
    nullptr};

static AudioSettingDescriptor s_nbSettings[] = {
    {"type_0", "TYPE0", SettingType::Enum, s_filter_types},
    {"type_1", "TYPE1", SettingType::Enum, s_filter_types},
    {"type_2", "TYPE2", SettingType::Enum, s_filter_types},
    {"type_3", "TYPE3", SettingType::Enum, s_filter_types},
    {"type_4", "TYPE4", SettingType::Enum, s_filter_types},
    {"type_5", "TYPE5", SettingType::Enum, s_filter_types},
    {"type_6", "TYPE6", SettingType::Enum, s_filter_types},
    {"type_7", "TYPE7", SettingType::Enum, s_filter_types},
    nullptr};

AudioNodeDescriptor* NBandEQNode::desc() {
    static AudioNodeDescriptor d {s_nbParams, s_nbSettings, 2};
    return &d;
}

class NBandEQNode::NBandEQNodeInternal : public AudioProcessor{
    friend class NBandEQNode;
public:
    NBandEQNodeInternal(NBandEQNode* self) : AudioProcessor(){
        m_filters.resize(2);
        m_filters[0].resize(8);
        m_filters[1].resize(8);
        for (int i = 0; i < 8; ++i){
            m_frequencies[i] = self->param(("frequency_"+std::to_string(i)).c_str());
            m_qs[i] = self->param(("Q_"+std::to_string(i)).c_str());
            m_gains[i] = self->param(("gain_"+std::to_string(i)).c_str());
            m_detunes[i] = self->param(("detune_"+std::to_string(i)).c_str());
            m_types[i] = self->setting(("type_"+std::to_string(i)).c_str());
            m_types[i]->setEnumeration(static_cast<uint32_t>(FilterType::ALLPASS));
            m_types[i]->setValueChanged([this]() {
                for (int j = 0; j < m_types.size(); ++j) {
                    if (m_types[j]->valueUint32() > static_cast<uint32_t>(FilterType::ALLPASS)) throw std::out_of_range("The" + std::to_string(j) +"th Filter type exceeds index of known types");
                }
            });
            m_enables[i] = false;
            m_filters[0][i].reset(new Biquad());
            m_filters[1][i].reset(new Biquad());
        }
    }

    virtual ~NBandEQNodeInternal(){}

    virtual void initialize() override {}
    virtual void uninitialize() override {}

    virtual void process(ContextRenderLock & r,  const lab::AudioBus * sourceBus, lab::AudioBus * destinationBus, int framesToProcess) override{
        if (!destinationBus->numberOfChannels())
            return;
        std::vector<AudioChannel> channelData(2);
        checkForDirtyCoefficients(r);
        updateCoefficientsIfNecessary(r, true);
        for (int i = 0; i < destinationBus->numberOfChannels(); ++i){
            float channeldata[framesToProcess];//TODO 待优化
            memcpy(channeldata, sourceBus->channel(i)->data(),framesToProcess * sizeof(float));
            channelData[i].set(channeldata, framesToProcess);
            for (int j = 0; j < m_filters[0].size(); ++j){
                if (m_enables[j]){
                    m_filters[i][j]->process(channelData[i].data(), channelData[i].mutableData(), framesToProcess);
                }
            }
            destinationBus->channel(i)->copyFrom(&channelData[i]);
        }
    }

    virtual void reset() override {}
    virtual double tailTime(ContextRenderLock & r) const override { return 0; } // TODO: how long tail
    virtual double latencyTime(ContextRenderLock & r) const override { return 0; }

    void checkForDirtyCoefficients(ContextRenderLock & r){
        // Snap to exact values first time after reset, then smooth for subsequent changes.
        while (!m_TypeHasJustReset.empty()){
            auto idx = m_TypeHasJustReset.front();
            m_frequencies[idx]->resetSmoothedValue();
            m_qs[idx]->resetSmoothedValue();
            m_gains[idx]->resetSmoothedValue();
            m_detunes[idx]->resetSmoothedValue();
            m_filterCoefficientsDirty.insert(idx);
            m_TypeHasJustReset.pop();
        }

        for (auto paramChangeIdx : m_paramHasJustReset){
            bool isStable1 = m_frequencies[paramChangeIdx]->smooth(r);
            bool isStable2 = m_qs[paramChangeIdx]->smooth(r);
            bool isStable3 = m_gains[paramChangeIdx]->smooth(r);
            bool isStable4 = m_detunes[paramChangeIdx]->smooth(r);
            if (!(isStable1 && isStable2 && isStable3 && isStable4)) m_filterCoefficientsDirty.insert(paramChangeIdx);
        }
        if (m_filterCoefficientsDirty.size() < m_paramHasJustReset.size()){
            std::set<int> intersection;
            std::set_intersection(m_filterCoefficientsDirty.begin(), m_filterCoefficientsDirty.end(), m_paramHasJustReset.begin(), m_paramHasJustReset.end(), std::insert_iterator<std::set<int>>(intersection,intersection.begin()));
            m_paramHasJustReset = intersection;
        }
    }

    void updateCoefficientsIfNecessary(ContextRenderLock & r, bool useSmoothing){
//        for (int i = 0; i < m_types.size(); ++i){ //TODO:逻辑copy自BiquadFilter，待检验
//            m_frequencies[i]->smooth(r);
//            m_qs[i]->smooth(r);
//            m_gains[i]->smooth(r);
//            m_detunes[i]->smooth(r);
//        }

        for (auto idx : m_filterCoefficientsDirty){
            double freq;
            double q_val;
            double gain;
            double detune;
            if (useSmoothing){
                freq = m_frequencies[idx]->smoothedValue();
                q_val = m_qs[idx]->smoothedValue();
                gain = m_gains[idx]->smoothedValue();
                detune = m_detunes[idx]->smoothedValue();
            }else{
                freq = m_frequencies[idx]->value();
                q_val = m_qs[idx]->value();
                gain = m_gains[idx]->value();
                detune = m_detunes[idx]->value();
            }

            // Convert from Hertz to normalized frequency 0 -> 1.
            double nyquist = r.context()->sampleRate() * 0.5f;
            double normalizedFrequency = freq / nyquist;

            // Offset frequency by detune
            if (detune)
            {
                normalizedFrequency *= std::pow(2.0, detune / 1200.0);
            }

            for (int j = 0; j < 2; ++j){
                // Configure the biquad with the new filter parameters for the appropriate type of filter.
                // clang-format off
                switch (m_types[idx]->valueUint32()){
                    case FilterType::LOWPASS:   m_filters[j][idx]->setLowpassParams(normalizedFrequency, q_val);       break;
                    case FilterType::HIGHPASS:  m_filters[j][idx]->setHighpassParams(normalizedFrequency, q_val);      break;
                    case FilterType::BANDPASS:  m_filters[j][idx]->setBandpassParams(normalizedFrequency, q_val);      break;
                    case FilterType::LOWSHELF:  m_filters[j][idx]->setLowShelfParams(normalizedFrequency, gain);       break;
                    case FilterType::HIGHSHELF: m_filters[j][idx]->setHighShelfParams(normalizedFrequency, gain);      break;
                    case FilterType::PEAKING:   m_filters[j][idx]->setPeakingParams(normalizedFrequency, q_val, gain); break;
                    case FilterType::NOTCH:     m_filters[j][idx]->setNotchParams(normalizedFrequency, q_val);         break;
                    case FilterType::ALLPASS:   m_filters[j][idx]->setAllpassParams(normalizedFrequency, q_val);        break;
                    default: break;
                }
            }
        }
        m_filterCoefficientsDirty.clear();
    }

    void paramsChanged(int index){
        m_filterCoefficientsDirty.insert(index);
    }

    // so DSP kernels know when to re-compute coefficients
    std::set<int> m_filterCoefficientsDirty;
    std::queue<int> m_TypeHasJustReset;
    std::set<int> m_paramHasJustReset;

    std::vector<std::shared_ptr<AudioSetting>> m_types{8};
    std::vector<std::shared_ptr<AudioParam>> m_frequencies{8};
    std::vector<std::shared_ptr<AudioParam>> m_qs{8};
    std::vector<std::shared_ptr<AudioParam>> m_gains{8};
    std::vector<std::shared_ptr<AudioParam>> m_detunes{8};
    std::vector<bool> m_enables{false, false, false,false, false, false, false, false};
    std::vector<std::vector<std::unique_ptr<Biquad>>> m_filters;//外层数量表示通道数
};

NBandEQNode::NBandEQNode(AudioContext& ac): AudioBasicProcessorNode(ac, *desc()){
    nBandEqNodeInternal_impl = new NBandEQNodeInternal(this);
    m_processor.reset(nBandEqNodeInternal_impl);
    initialize();
}

NBandEQNode::~NBandEQNode(){
    if (isInitialized()) uninitialize();
}

void NBandEQNode::enable(bool able, int index)
{
    if (index == -1)
        nBandEqNodeInternal_impl->m_enables.assign(nBandEqNodeInternal_impl->m_enables.size(), able);
    else
        nBandEqNodeInternal_impl->m_enables[index] = able;

}

void NBandEQNode::setType(int index, FilterType type)
{
    nBandEqNodeInternal_impl->m_types[index]->setUint32(uint32_t(type));
    nBandEqNodeInternal_impl->m_TypeHasJustReset.push(index);
}

std::shared_ptr<AudioParam> NBandEQNode::frequency(int index)
{
    nBandEqNodeInternal_impl->m_paramHasJustReset.insert(index);
    return nBandEqNodeInternal_impl->m_frequencies[index];
}

std::shared_ptr<AudioParam> NBandEQNode::q(int index)
{
    nBandEqNodeInternal_impl->m_paramHasJustReset.insert(index);
    return nBandEqNodeInternal_impl->m_qs[index];
}

std::shared_ptr<AudioParam> NBandEQNode::gain(int index)
{
    nBandEqNodeInternal_impl->m_paramHasJustReset.insert(index);
    return nBandEqNodeInternal_impl->m_gains[index];
}

std::shared_ptr<AudioParam> NBandEQNode::detune(int index)
{
    nBandEqNodeInternal_impl->m_paramHasJustReset.insert(index);
    return nBandEqNodeInternal_impl->m_detunes[index];
}

}