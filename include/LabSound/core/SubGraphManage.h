//
// Created by 乔迁 on 2023/11/2.
//

#ifndef LabSound_SubGraphNode_h
#define LabSound_SubGraphNode_h

#include "LabSound/core/GainNode.h"

namespace lab{

class SubGraphManage{
public:
    SubGraphManage(AudioContext& ac):m_context(ac){};
    virtual ~SubGraphManage() = default;

    std::shared_ptr<AudioNode> getFrontNode(){return m_frontNode;}
    std::shared_ptr<AudioNode> getRearNode(){return m_rearNode;}

protected:
    std::shared_ptr<AudioNode> m_frontNode = nullptr;
    std::shared_ptr<AudioNode> m_rearNode = nullptr;
    std::vector<AudioNode> m_nodes;

    AudioContext& m_context;
};

}


#endif  // LabSound_SubGraphNode_h


