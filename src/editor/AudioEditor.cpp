//
// Created by 乔迁 on 2023/11/7.
//

#include "LabSound/editor/AudioEditor.h"
#include "LabSound/backends/AudioDevice_RtAudio.h"
#include "LabSound/backends/AudioDevice_Miniaudio.h"
#include "LabSound/core/ClipManage.h"
#include "LabSound/core/TrackManage.h"
#include "LabSound/extended/RecorderNode.h"
#include "LabSound/core/AnalyserNode.h"
#include "LabSound/core/PannerNode.h"
#include "internal/AudioUtilities.h"
#include "nlohmann/json.hpp"

#ifdef WIN32
#define DART_API extern "C" __declspec(dllexport)
#else
#define DART_API extern "C" __attribute__((visibility("default"))) __attribute__((used))
#endif


namespace lab{

inline std::pair<AudioStreamConfig, AudioStreamConfig> GetDefaultAudioDeviceConfiguration(const bool with_input = true)
{
#if TARGET_OS_IOS
    const std::vector<AudioDeviceInfo> audioDevices = lab::AudioDevice_Miniaudio::MakeAudioDeviceList();
#else
    const std::vector<AudioDeviceInfo> audioDevices = lab::AudioDevice_RtAudio::MakeAudioDeviceList();
#endif
    AudioDeviceInfo defaultOutputInfo, defaultInputInfo;
    for (auto & info : audioDevices) {
        if (info.is_default_output)
            defaultOutputInfo = info;
        if (info.is_default_input)
            defaultInputInfo = info;
    }

    AudioStreamConfig outputConfig;
    if (defaultOutputInfo.index != -1) {
        outputConfig.device_index = defaultOutputInfo.index;
        outputConfig.desired_channels = std::min(uint32_t(2), defaultOutputInfo.num_output_channels);
        outputConfig.desired_samplerate = defaultOutputInfo.nominal_samplerate;
    }

    AudioStreamConfig inputConfig;
    if (with_input) {
        if (defaultInputInfo.index != -1) {
            inputConfig.device_index = defaultInputInfo.index;
            inputConfig.desired_channels = std::min(uint32_t(1), defaultInputInfo.num_input_channels);
            inputConfig.desired_samplerate = defaultInputInfo.nominal_samplerate;
        }
        else {
            throw std::invalid_argument("the default audio input device was requested but none were found");
        }
    }

    // RtAudio doesn't support mismatched input and output rates.
    // this may be a pecularity of RtAudio, but for now, force an RtAudio
    // compatible configuration
    if (defaultOutputInfo.nominal_samplerate != defaultInputInfo.nominal_samplerate) {
        float min_rate = std::min(defaultOutputInfo.nominal_samplerate, defaultInputInfo.nominal_samplerate);
        inputConfig.desired_samplerate = min_rate;
        outputConfig.desired_samplerate = min_rate;
        printf("Warning ~ input and output sample rates don't match, attempting to set minimum");
    }
    return {inputConfig, outputConfig};
}

int AudioEditor::init(EditorInfo initInfo)
{
    AudioStreamConfig _inputConfig;

    AudioStreamConfig _outputConfig;
    auto config = GetDefaultAudioDeviceConfiguration(true);
    _inputConfig = config.first;
    _outputConfig = config.second;
#if TARGET_OS_IOS
    std::shared_ptr<lab::AudioDevice_Miniaudio> device(new lab::AudioDevice_Miniaudio(_inputConfig, _outputConfig));
#else
    std::shared_ptr<lab::AudioDevice_RtAudio> device(new lab::AudioDevice_RtAudio(_inputConfig, _outputConfig));
#endif
    m_context = std::make_shared<lab::AudioContext>(initInfo.isOffLine, true);
    m_playerDestinationNode = std::make_shared<lab::AudioDestinationNode>(*m_context.get(), device);
    device->setDestinationNode(m_playerDestinationNode);
    m_context->setDestinationNode(m_playerDestinationNode);

    ContextRenderLock r(m_context.get(), "audio_editor_init");
    m_masterGainNode = std::make_shared<GainNode>(*m_context);
    m_masterAnalysisNode = std::make_shared<AnalyserNode>(*m_context);
    m_context->addAutomaticPullNode(m_masterAnalysisNode);

    for (int i = 0; i < initInfo.trackIdsLength; ++i){
        auto track = std::make_shared<TrackManage>(*m_context, *(initInfo.trackIds + i));
        m_context->connect(m_masterGainNode, track->getRearNode());
        m_tracksInfo.push_back(track);
        m_trackIds.push_back(initInfo.trackIds[i]);
    }

    for (int i = 0; i < initInfo.clipPathMappingLength; ++i){
        auto clip = std::make_shared<ClipManage>(*m_context, (*(initInfo.clipPathMapping+i)).clipId);
        clip->setFilePath(r, (*(initInfo.clipPathMapping + i)).clipPath);
        m_clipsInfo.push_back(clip);
        m_clipIds.push_back((*(initInfo.clipPathMapping+i)).clipId);
    }

    for (int i = 0; i < initInfo.clipTrackMappingLength; ++i){
        m_context->connect(getTrackWithId((*(initInfo.clipTrackMapping+i)).trackId)->getFrontNode(), getClipWitchId((*(initInfo.clipTrackMapping+i)).clipId)->getRearNode());
        m_clipTrackMappings.push_back(initInfo.clipTrackMapping[i]);
    }

    m_context->connect(m_masterAnalysisNode, m_masterGainNode);
    m_context->connect(m_playerDestinationNode, m_masterGainNode);
    m_hrtfPath = initInfo.hrtfImpulsePath;
    return 0;
}

int AudioEditor::addTrack(char* trackId)
{
    auto newTrack = std::make_shared<TrackManage>(*m_context.get(), trackId);
    m_context->connect(m_masterGainNode, newTrack->getRearNode());
    m_tracksInfo.push_back(newTrack);
    m_trackIds.push_back(trackId);
    return 0;
}

int AudioEditor::removeTrack(char* trackId)
{
    if (std::find(m_trackIds.begin(), m_trackIds.end(), trackId) == m_trackIds.end()){
        LOG_ERROR("have no this track!!!");
        return -1;
    }
    for (auto track : m_tracksInfo){
        if (track->getTrackId() == trackId){
            m_context->disconnect(m_masterGainNode, track->getRearNode());
            m_tracksInfo.erase(std::find(m_tracksInfo.begin(), m_tracksInfo.end(), track));
            m_trackIds.erase(std::find(m_trackIds.begin(), m_trackIds.end(), trackId));
            break;
        }
    }

    for (auto mapping = m_clipTrackMappings.begin(); mapping != m_clipTrackMappings.end();){
        if (mapping->trackId == trackId){
            removeClip(mapping->trackId, mapping->clipId);
            m_clipTrackMappings.erase(mapping);
        }else{
            mapping++;
        }
    }
    return 0;
}

void AudioEditor::setTrackVolume(char* trackId, float volumeDb)
{
    for (auto track : m_tracksInfo){
        if (track->getTrackId() == trackId){
            track->updateTrackGain(volumeDb);
            break;
        }
    }
}

int AudioEditor::setClipBuffer(char* clipId, const int32_t *clipBufferArray){
    return 0;
}

int AudioEditor::addClip(char* audioFilePath, char* clipId, char* trackId)
{
    auto newClip = std::make_shared<ClipManage>(*m_context.get(), clipId);
    ContextRenderLock r(m_context.get(), "add clip");
    newClip->setFilePath(r, audioFilePath);
    if (trackId && connectTrack(clipId, trackId, newClip) < 0)
        return -1;
    m_clipsInfo.push_back(newClip);
    m_clipIds.push_back(clipId);
    return 0;
}

int AudioEditor::removeClip(char* trackId, char* clipId)
{
    if (std::find(m_clipIds.begin(), m_clipIds.end(), clipId) == m_clipIds.end()){
        LOG_ERROR("have no this clip!!!");
        return -1;
    }
    for (auto track : m_tracksInfo){
        if (track->getTrackId() == trackId){
            for (auto clip : m_clipsInfo){
                if (clip->getClipId() == clipId){
                    m_context->disconnect(track->getFrontNode(), clip->getRearNode());
                    LOG_INFO("m_clipsInfo.erase start!");
                    m_clipsInfo.erase(std::find(m_clipsInfo.begin(), m_clipsInfo.end(), clip));
                    LOG_INFO("m_clipsInfo.erase finish!");
                    m_clipIds.erase(std::find(m_clipIds.begin(), m_clipIds.end(), clipId));
                    break;
                }
            }
            LOG_INFO("m_clipsInfo.erase for loop finish!");
        }
    }
    return 0;
}

void AudioEditor::updateClipSchedule(char* clipId, float offSet, float beginTime, float endTime)
{
    for (auto clip : m_clipsInfo){
        if (clip->getClipId() == clipId){
            clip->updateClipSchedule(offSet);
        }
    }
    return;
}


void AudioEditor::switchToSaveMode(const char* saveFilePath, float beginTime, float endTime)
{
    m_playerDestinationNode->device()->stop();
    m_context->disconnect(m_playerDestinationNode);
    m_context->synchronizeConnections();

    AudioStreamConfig offlineConfig;
    offlineConfig.device_index = 0;
    offlineConfig.desired_samplerate = m_context->sampleRate();
    offlineConfig.desired_channels = 2;
    AudioStreamConfig inputConfig = {};

    m_context->setOfflineMode(true);
    m_saveDestinationNode = std::make_shared<lab::AudioDestinationNode>(*m_context.get(), std::make_unique<lab::AudioDevice_Null>(inputConfig, offlineConfig));
    m_recorderNode = std::make_shared<RecorderNode>(*m_context.get(), offlineConfig);
    {
        ContextRenderLock r(m_context.get(), "save mode");
        m_context->seek(r, beginTime);
    }
    m_recorderNode->startRecording();
    m_context->setDestinationNode(m_saveDestinationNode);
    m_context->connect(m_recorderNode, m_masterGainNode);
    m_context->connect(m_saveDestinationNode, m_recorderNode);

    auto bus = std::make_shared<AudioBus>(2, 128);
    m_saveDestinationNode->offlineRender(bus.get(), offlineConfig.desired_samplerate * 60);
    m_recorderNode->stopRecording();
    m_recorderNode->writeRecordingToWav(saveFilePath, false);
}

void AudioEditor::saveOneClip(char* clipId, const char* saveFilePath){
    return;
}

void AudioEditor::saveOneTrack(char* trackId, const char* saveFilePath){
    return;
}


std::shared_ptr<TrackManage> AudioEditor::getTrackWithId(std::string trackId)
{
    for (auto track : m_tracksInfo){
        if (track->getTrackId() == trackId)
            return track;
    }
    return nullptr;
}

std::shared_ptr<ClipManage> AudioEditor::getClipWitchId(std::string clipId)
{
    for (auto clip : m_clipsInfo){
        if (clip->getClipId() == clipId)
            return clip;
    }
    return nullptr;
}

void AudioEditor::updateSpeedAndPitch(float speedScale, float noteDiff)
{
    if (m_playerDestinationNode){
        m_playerDestinationNode->device()->setTimePitchScale(speedScale, powf(2.0, float((noteDiff / 12.0))));
    }
}

int AudioEditor::addTrackEffect(char* trackId, char* effectType, char* nodeId, char* preNodeId, char* nextNodeId)
{
    for (auto track : m_tracksInfo){
        if (track->getTrackId()== trackId){
            return track->addEffect(effectType, nodeId, preNodeId, nextNodeId) == nullptr ? -1 : 0;
        }
    }
}

int AudioEditor::removeTrackEffect(char* trackId, char* effectId)
{
    for (auto track : m_tracksInfo){
        if (track->getTrackId()== trackId)
            return track->removeEffect(effectId);
    }
    return 0;
}

void AudioEditor::updateTrackEffectParam(char* trackId, char* nodeId, char* paramName, float paramValue)
{
    for (auto track : m_tracksInfo){
        if (track->getTrackId()== trackId){
            return track->updateEffectParam(nodeId, paramName, paramValue);
        }
    }
    return;
}

int AudioEditor::sendToBus(char* sourceTrackId, char* destTrackId, float volumeDb){
    return 0;
}

void AudioEditor::updateSourcePosition(float x, float y, float z) {
    if (!m_context->hrtfDatabaseLoader()){
        if ("" == m_hrtfPath || !m_context->loadHrtfDatabase(m_hrtfPath))
            return;
    }
    if (!m_pannerNode){
        m_pannerNode = std::make_shared<PannerNode>(*m_context);
        m_context->disconnect(m_playerDestinationNode, m_masterGainNode);
        m_context->connect(m_pannerNode, m_masterGainNode);
        m_context->connect(m_playerDestinationNode, m_pannerNode);
    }
    m_pannerNode->setPanningModel(PanningModel::HRTF);
    m_pannerNode->setVelocity(4, 0, 0);
    m_pannerNode->setPosition(x, y, z);
}


int AudioEditor::deseriGraph(std::string jObjString){
    nlohmann::json jobj = nlohmann::json::parse(jObjString);
    if ((jobj["tracks"] == nullptr)) {
        LOG_ERROR("Have no tracks to build!!!");
        return -1;
    }

    try{
        for (auto trackInfo : jobj["tracks"]) { //生成轨和对应的效果器
            char* trackId = trackInfo["id"].get<std::string>().data();
            float trackGain = trackInfo["gain"].get<float>();
            addTrack(trackId);
            setTrackVolume(trackId, trackGain);
            for (auto effectNodeInfo : trackInfo["nodes"]) {
                char* effectId = effectNodeInfo["id"].get<std::string>().data();
                char* effectType = effectNodeInfo["type"].get<std::string>().data();
                char* preNodeId =  effectNodeInfo["pre_node_id"].get<std::string>().data();
                char* nextNodeId =  effectNodeInfo["next_node_id"].get<std::string>().data();
                for (auto track : m_tracksInfo){
                    if (track->getTrackId()== trackId){
                        auto node = track->addEffect(effectType, effectId, preNodeId, nextNodeId);
                        node->deSerializeParams(effectNodeInfo["params"]);
                    }
                }
            }
        }

        for (auto clipInfo : jobj["clips"]){
            char* clipId = clipInfo["id"].get<std::string>().data();
            char* filePath = clipInfo["file_path"].get<std::string>().data();
            char* offSet = clipInfo["offset"].get<std::string>().data();
            addClip(filePath, clipId);
        }

        for (auto conn :jobj["clip_track_conns"]){  //clip与track连接
            char* clipId = conn["clip_id"].get<std::string>().data();
            char* trackId = conn["track_id"].get<std::string>().data();
            connectTrack(clipId, trackId);
        }
    }catch(...){
        LOG_ERROR("SeriGraph error: graph cannot be used");
        return -1;
    }
    return 0;
}

std::string AudioEditor::seriGraph(){
    nlohmann::json graphJson;

    for (auto track : m_tracksInfo){
        nlohmann::json trackJson;
        trackJson["id"] = track.get()->getTrackId();
        trackJson["gain"] = AudioUtilities::linearToDecibels((dynamic_pointer_cast<GainNode>(track.get()->getRearNode())).get()->gain()->value());
        for (auto nodeInfo : track.get()->getNodesInfo()) {
            nlohmann::json nodeJson;
            nodeJson["id"] = nodeInfo.id;
            nodeJson["type"] = nodeInfo.type;
            nodeJson["pre_node_id"] = nodeInfo.preNodeId;
            nodeJson["next_node_id"]= nodeInfo.nextNodeId;
            nodeJson["params"] = nodeInfo.node.get()->serializeParams();
            trackJson["nodes"].push_back(nodeJson);
        }
        graphJson["tracks"].push_back(trackJson);
    }

    for (auto clip : m_clipsInfo){
        nlohmann::json clipJson;
        std::string clipId = clip.get()->getClipId();
        clipJson["id"] = clipId;
        clipJson["file_path"] = clip->getFilePath();
        clipJson["offset"] = 0;
        graphJson["clips"].push_back(clipJson);
    }

    for (auto clipTrackConn : m_clipTrackMappings){
        nlohmann::json connJson;
        connJson["clip_id"] = clipTrackConn.clipId;
        connJson["track_id"] = clipTrackConn.trackId;
        graphJson["clip_track_conns"].push_back(connJson);
    }

    return graphJson.dump();
}


int AudioEditor::connectTrack(char* clipId, char* trackId, std::shared_ptr<ClipManage> clip){
    if (std::find(m_trackIds.begin(), m_trackIds.end(), trackId) == m_trackIds.end()){
        LOG_ERROR("have no this track!!!");
        return -1;
    }

    for (auto track = m_tracksInfo.begin(); track != m_tracksInfo.end(); track++){
        if (track->get()->getTrackId() == trackId){
            if (clip){
                m_context->connect(track->get()->getFrontNode(), clip->getRearNode());
            }else{
                for (auto clipManage : m_clipsInfo){
                    if (clipManage->getClipId() == clipId)
                        m_context->connect(track->get()->getFrontNode(), clipManage->getRearNode());
                }
            }
            break;
        }
    }
    m_clipTrackMappings.emplace_back(clipId, trackId);
    return 0;
}


DART_API AudioEditor* create_editor(){
    return new AudioEditor;
}

DART_API int init_editor(AudioEditor* editor, EditorInfo info){
    return editor->init(info);
}

DART_API void start(AudioEditor editor){
    auto context = editor.getContext();
    if (context)
        context->start();
}

DART_API void pause(AudioEditor editor){
    auto context = editor.getContext();
    if (context)
        context->suspend();
}

DART_API void resume(AudioEditor editor){
    auto context = editor.getContext();
    if (context)
        context->resume();
}

DART_API void seek(AudioEditor editor, float seekTime){
    auto context = editor.getContext();
    if (context){
        ContextRenderLock lk(context.get(), "seek");//TODO 后期看可不可以改为Editor成员变量锁
        context->seek(lk, seekTime);
    }
}

DART_API void loop(AudioEditor editor, float st, float sp){
    auto context = editor.getContext();
    if (context)
        context->loop(st, sp);
}

DART_API void endLoop(AudioEditor editor){
    auto context = editor.getContext();
    if (context)
        context->cancelLoop();
}

DART_API void readFile(char* readFilePath){

}

DART_API void writeFile(char* outFilePath){

}

}