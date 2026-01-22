//
// Created by 乔迁 on 2023/11/22.
//

#include "LabSound/core/ByPassNode.h"
#include "LabSound/core/AudioNodeInput.h"
#include "LabSound/core/AudioNodeOutput.h"
#include "LabSound/core/AudioBus.h"

namespace lab{

AudioNodeDescriptor * ByPassNode::desc(){
    AudioNodeDescriptor d {nullptr, nullptr,2};
    return &d;
}

ByPassNode::ByPassNode(AudioContext& ac): AudioNode(ac, AudioNodeDescriptor{nullptr, nullptr,2}){
    addInput(std::unique_ptr<AudioNodeInput>(new AudioNodeInput(this)));
    initialize();
}

void ByPassNode::process(ContextRenderLock & r, int bufferSize) {
    AudioBus * outputBus = output(0)->bus(r);
    AudioBus * inputBus = input(0)->bus(r);

    if (!isInitialized() || !input(0)->isConnected() || !inputBus)
    {
        if (outputBus)
            outputBus->zero();
        return;
    }

    if (inputBus != outputBus)
    {
        outputBus->copyFrom(*inputBus);
    }
};


}