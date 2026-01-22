//
// Created by 乔迁 on 2023/11/15.
// 直通节点，对音频不做任何处理，用作不同图连接的接口节点

#ifndef LABSOUND_BYPASSNODE_H
#define LABSOUND_BYPASSNODE_H

#include "LabSound/core/AudioNode.h"

namespace lab{


class ByPassNode: public AudioNode{
public:
    ByPassNode(AudioContext& ac);
    ~ByPassNode() = default;


    static AudioNodeDescriptor * desc();
    static const char* static_name() {return "ByPass";}
    virtual const char* name() const override{return static_name();}

    virtual void process(ContextRenderLock & r, int bufferSize) override;
    virtual void reset(ContextRenderLock & r) override{return;};

protected:
    virtual double tailTime(ContextRenderLock & r) const override { return 0; }
    virtual double latencyTime(ContextRenderLock & r) const override { return 0; }
};

}



#endif  // LABSOUND_BYPASSNODE_H