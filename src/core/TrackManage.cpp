//
// Created by 乔迁 on 2023/11/10.
//

#include "LabSound/core/TrackManage.h"
#include "LabSound/core/AudioScheduledSourceNode.h"
#include "LabSound/core/ByPassNode.h"
#include "LabSound/core/SoundTouchNode.h"
#include "internal/AudioUtilities.h"
#include "LabSound/core/AudioSetting.h"
#include "LabSound/extended/Registry.h"

namespace lab{

TrackManage::TrackManage(AudioContext & ac, std::string trackId): SubGraphManage(ac)
{
    m_trackId = trackId;
    m_trackGainNode = std::make_shared<GainNode>(ac);
    m_frontNode = std::make_shared<ByPassNode>(ac);
    m_rearNode = m_trackGainNode;
    ac.connect(m_rearNode,m_frontNode);
    m_nodeFactory = &NodeRegistry::Instance();
}

void TrackManage::updateTrackGain(float dbGain)
{
    if (m_trackGainNode)
        m_trackGainNode->gain()->setValue(AudioUtilities::decibelsToLinear(dbGain));
}

std::shared_ptr<AudioNode> TrackManage::addEffect(char* effectType, char* nodeId, char* preNodeId, char* nextNodeId)
{
    std::shared_ptr<AudioNode> newNode(m_nodeFactory->Create(effectType, m_context));
    newNode->nodeId() = nodeId;
    std::shared_ptr<AudioNode> preNode= nullptr;
    std::shared_ptr<AudioNode> nextNode= nullptr;
    if (preNodeId[0] == '\0')
        preNode = m_frontNode;
    if (nextNodeId[0] == '\0')
        nextNode = m_rearNode;
    if (!preNode || !nextNode){
        for (auto nodeInfo : m_nodesInfo){
            if (nodeInfo.node->nodeId() == preNodeId)
                preNode = nodeInfo.node;
            if (nodeInfo.node->nodeId() == nextNodeId)
                nextNode = nodeInfo.node;
        }
    }
    if (!m_context.isConnected(nextNode, preNode)){
        LOG_ERROR("nextNode and preNode are not connected");
        return nullptr;
    }
    m_context.disconnect(nextNode, preNode);
    m_context.connect(newNode, preNode);
    m_context.connect(nextNode, newNode);

    m_nodesInfo.emplace_back(nodeId, effectType, preNodeId, nextNodeId, newNode);
    return newNode;
}

int TrackManage::removeEffect(char* idToDelete)
{
    std::shared_ptr<AudioNode> deleteNode = nullptr;
    std::shared_ptr<AudioNode> preNode = nullptr;
    std::shared_ptr<AudioNode> nextNode = nullptr;

    for (auto it = m_nodesInfo.begin(); it != m_nodesInfo.end();){
        if (std::strcmp(it->id, idToDelete) == 0){// find remove node
            deleteNode = it->node;
            for (auto& pre_next_info: m_nodesInfo){
                if (pre_next_info.id == it->preNodeId){// find pre node
                    preNode = pre_next_info.node;
                    pre_next_info.nextNodeId =  it->nextNodeId;}
                if (pre_next_info.id == it->nextNodeId){//find  next node
                    nextNode = pre_next_info.node;
                    pre_next_info.preNodeId =  it->preNodeId;}
            }
            it = m_nodesInfo.erase(it);
            break;
        }else{
            ++it;
        }
    }

    m_context.disconnect(nextNode, deleteNode);
    m_context.disconnect(deleteNode, preNode);
    m_context.connect(nextNode, preNode);

    return 0;
}

void TrackManage::updateEffectParam(char* nodeId, char* paramName, float value)
{
    for (auto nodeInfo : m_nodesInfo){
        if (nodeInfo.node->nodeId() == nodeId){
            if (nodeInfo.node->param(paramName))
                nodeInfo.node->param(paramName)->setValue(value);
            if (nodeInfo.node->setting(paramName))
                nodeInfo.node->setting(paramName)->setFloat(value);
        }
    }
}


}