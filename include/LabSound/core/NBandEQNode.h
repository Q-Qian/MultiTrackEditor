//
// Created by 乔迁 on 2024/2/20.
//

#ifndef LABSOUND_NBANDEQNODE_H
#define LABSOUND_NBANDEQNODE_H

#include "LabSound/core/AudioBasicProcessorNode.h"

namespace lab{

class Biquad;

class NBandEQNode : public AudioBasicProcessorNode{
    class NBandEQNodeInternal;
    NBandEQNodeInternal *nBandEqNodeInternal_impl;

public:
    NBandEQNode(AudioContext &ac);
    virtual ~NBandEQNode();

    static const char* static_name() { return "NBandEQ"; }
    virtual const char* name() const override { return static_name(); }
    static AudioNodeDescriptor * desc();

    /***
     * 设置滤波器状态
     * @param able true:生效；false:失效
     * @param index 设置第几个滤波器，-1:设置所有滤波器
     */
    void enable(bool able, int index = -1);
    void setType(int index, FilterType type);

    std::shared_ptr<AudioParam> frequency(int index);
    std::shared_ptr<AudioParam> q(int index);
    std::shared_ptr<AudioParam> gain(int index);
    std::shared_ptr<AudioParam> detune(int index);
};

}

#endif  // LABSOUND_NBANDEQNODE_H
