//
// Created by 乔迁 on 2023/11/7.
//

#ifndef LABSOUND_AUDIOEDITOR_H
#define LABSOUND_AUDIOEDITOR_H

#include <string>
#include <map>
//#include "../third_party/nlohmann/json.hpp"

namespace lab
{

class AudioContext;
class RecorderNode;
class AudioDestinationNode;
class TrackManage;
class ClipManage;
class GainNode;
class AnalyserNode;
class PannerNode;

    struct ClipTrackMap
    {
        char *clipId;
        char *trackId;
        ClipTrackMap(char * clip, char * track) : clipId(clip), trackId(track) {};
    };

    struct ClipPathMap
    {
        char *clipId;
        char *clipPath;
        ClipPathMap(char * id, char * path) : clipId(id), clipPath(path) {};
    };

    struct EditorInfo
    {
        int isOffLine = 0;
        int sampleRate = 0;
        char** trackIds;
        int trackIdsLength = 0;
        ClipTrackMap* clipTrackMapping;
        int clipTrackMappingLength = 0;
        ClipPathMap* clipPathMapping;
        int clipPathMappingLength = 0;
        char *hrtfImpulsePath;

        EditorInfo(int offline, int rate, char** ids, int idsLength, ClipTrackMap* trackMapping, int trackMappingLength, ClipPathMap* pathMapping, int pathMappingLength, char* hrtfFile)
            : isOffLine(offline)
            , sampleRate(rate)
            , trackIds(ids)
            , trackIdsLength(idsLength)
            , clipTrackMapping(trackMapping)
            , clipTrackMappingLength(trackMappingLength)
            , clipPathMapping(pathMapping)
            , clipPathMappingLength(pathMappingLength)
            , hrtfImpulsePath(hrtfFile)
        {
        }
    };

    typedef void (*AudioEditorCallBack)(float);

    class AudioEditor{
    public:
        AudioEditor() = default;
        ~AudioEditor() = default;

        int init(EditorInfo initInfo);

        int addTrack(char* trackId);
        int removeTrack(char* trackId);
        void setTrackVolume(char* trackId, float volumeDb);
        /**
         * @param trackId
         * @param effectType
         * @param nodeId
         * @param preNodeId
         * @param nextNodeId
         * @return
         */
        int addTrackEffect(char* trackId, char* effectType, char* nodeId, char* preNodeId = "", char* nextNodeId = "");
        int removeTrackEffect(char* trackId, char* effectId);
        void updateTrackEffectParam(char* trackId, char* nodeId, char* paramName, float paramValue);
        int sendToBus(char* sourceTrackId, char* destTrackId, float volumeDb = 0);

        int setClipBuffer(char* clipId, const int32_t *clipBufferArray);
        int addClip(char* audioFilePath, char* clipId, char* trackId = nullptr);
        int removeClip(char* trackId, char* clipId);
        void updateClipSchedule(char* clipId, float offSet, float beginTime= 0, float endTime = -1);

        void switchToSaveMode(const char* saveFilePath, float beginTime = 0, float endTime = -1);//TODO add lock
        void saveOneClip(char* clipId, const char* saveFilePath);
        void saveOneTrack(char* trackId, const char* saveFilePath);

        /**
         * 调节所有轨的速度和音高
         * @param speedScale 变速系数，0.5表示慢速，2.0表示快速
         * @param noteDiff 变调数，-12表示降一个八度，12表示升一个八度，-1表示降一个半音，1表示升一个半音
         */
        void updateSpeedAndPitch(float speedScale = 1.0, float noteDiff = 0);
        void updateSourcePosition(float x, float y, float z);

        std::shared_ptr<AudioContext> getContext(){
            if (m_context)
                return m_context;
        }
        std::shared_ptr<AnalyserNode> getAnalysis(){
            if (m_masterAnalysisNode)
                return m_masterAnalysisNode;
        }

        int deseriGraph(std::string jObjString);
        std::string seriGraph();
    private:
        int connectTrack(char* clipId, char* trackId, std::shared_ptr<ClipManage> clip = nullptr);

    private:
        std::shared_ptr<TrackManage> getTrackWithId(std::string trackId);
        std::shared_ptr<ClipManage> getClipWitchId(std::string clipId);

        std::shared_ptr<AudioContext> m_context = nullptr;
        std::string m_hrtfPath;

        std::vector<std::shared_ptr<TrackManage>> m_tracksInfo;
        std::vector<std::shared_ptr<ClipManage>> m_clipsInfo;
        std::vector<std::string> m_trackIds;
        std::vector<std::string> m_clipIds;
        std::vector<ClipTrackMap> m_clipTrackMappings;

        //各Track mix之后处理的节点
        std::shared_ptr<GainNode> m_masterGainNode = nullptr;
        std::shared_ptr<AnalyserNode> m_masterAnalysisNode = nullptr;
        std::shared_ptr<RecorderNode> m_recorderNode = nullptr;
        std::shared_ptr<AudioDestinationNode> m_playerDestinationNode = nullptr;
        std::shared_ptr<AudioDestinationNode> m_saveDestinationNode = nullptr;
        std::shared_ptr<PannerNode> m_pannerNode = nullptr;
    };

}
#endif  // LABSOUND_AUDIOEDITOR_H
