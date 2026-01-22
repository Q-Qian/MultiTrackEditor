//
// Created by 乔迁 on 2023/11/2.
//

#ifndef LABSOUND_TRACKMANAGE_H
#define LABSOUND_TRACKMANAGE_H

//trackManger
//---->frontNode------>effectNodes------>rearNode(gainNode)---->

#include "LabSound/core/SubGraphManage.h"

namespace lab{
class SoundTouchNode;
class NodeRegistry;

class TrackManage : public SubGraphManage{
    typedef struct nodeLinkInfo{
        char* id;
        char* type;
        char* preNodeId;
        char* nextNodeId;
        std::shared_ptr<AudioNode> node = nullptr;

        nodeLinkInfo(char* id, char* effectType, char* preNodeId, char* nextNodeId, std::shared_ptr<AudioNode> newNode)
            : id(id), type(effectType), preNodeId(preNodeId), nextNodeId(nextNodeId), node(newNode) {}
    }nodeLinkInfo;
public:
    TrackManage(AudioContext & ac, std::string trackId);
    ~TrackManage() = default;

    std::string getTrackId(){return m_trackId;}
    std::shared_ptr<AudioNode> addEffect(char* effectType, char* nodeId, char* preNodeId, char* nextNodeId);
    int removeEffect(char* idToDelete);

    void updateEffectParam(char* nodeId, char* paramName, float value);
    void updateTrackGain(float dbGain);

    std::vector<nodeLinkInfo> getNodesInfo(){return m_nodesInfo;}

private:
    std::string m_trackId = "";
    std::shared_ptr<GainNode> m_trackGainNode = nullptr;
    std::vector<nodeLinkInfo> m_nodesInfo;//track里的效果器只允许单链式连接，不支持一对多或多对一
    NodeRegistry* m_nodeFactory = nullptr;
};

}


#endif  // LABSOUND_TRACKMANAGE_H
