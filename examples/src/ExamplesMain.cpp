// SPDX-License-Identifier: BSD-2-Clause
// Copyright (C) 2015+, The LabSound Authors. All rights reserved.

#define USE_LIVE
#include "Examples.hpp"
#include <fstream>
#include <OpenGL/gl.h>

/*
 Note for Airpods ~ airpods only present a mono output if the
 default input device is set to airpods
 - if you change the input device to the mac book internal microphone,
   then the airpods work in stereo; strange behavior.
    https://discussions.apple.com/thread/252088121
*/

void Wait(uint32_t ms)
{
    int32_t remainder = static_cast<int32_t>(ms);
    while (remainder > 200) {
        remainder -= 200;
        std::chrono::milliseconds t(200);
        std::this_thread::sleep_for(t);
    }
    if (remainder < 200 && remainder > 0) {
        std::chrono::milliseconds t(remainder);
        std::this_thread::sleep_for(t);
    }
}

int main(int argc, char *argv[]) try
{
//    enum Passing { pass, fail };
//    enum Skip { yes, no };
//    struct Example {
//        Passing passing;
//        Skip skip;
//        labsound_example* example;
//    };
//
//    AudioStreamConfig _inputConfig;
//    AudioStreamConfig _outputConfig;
//    auto config = GetDefaultAudioDeviceConfiguration(true);
//
//    _inputConfig = config.first;
//    _outputConfig = config.second;
//    std::shared_ptr<lab::AudioDevice_RtAudio> device(new lab::AudioDevice_RtAudio(_inputConfig, _outputConfig));
//    auto context = std::make_shared<lab::AudioContext>(false, true);
//    auto destinationNode = std::make_shared<lab::AudioDestinationNode>(*context.get(), device);
//    device->setDestinationNode(destinationNode);
//    context->setDestinationNode(destinationNode);
//
//    const bool NoInput = false;
//    const bool UseInput = true;
//
//    Example examples[] = {
//
//        { Passing::pass, Skip::yes, new ex_devices(context, NoInput) },
//        { Passing::pass, Skip::no, new ex_play_file(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_simple(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_osc_pop(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_playback_events(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_offline_rendering(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_tremolo(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_frequency_modulation(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_runtime_graph_update(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_microphone_loopback(context, UseInput) },//can't run
//        { Passing::pass, Skip::yes, new ex_microphone_reverb(context, UseInput) },
//        { Passing::pass, Skip::yes, new ex_peak_compressor(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_stereo_panning(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_hrtf_spatialization(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_convolution_reverb(context, NoInput) }, // note: exhibits severe popping
//        { Passing::pass, Skip::yes, new ex_misc(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_dalek_filter(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_redalert_synthesis(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_wavepot_dsp(context, NoInput) },
//        { Passing::pass, Skip::yes, new ex_granulation_node(context, NoInput) }, // note: node is under development
//        { Passing::pass, Skip::yes, new ex_poly_blep(context, NoInput) },
//        { Passing::fail, Skip::yes, new ex_split_merge(context, NoInput) },
//        { Passing::fail, Skip::yes, new ex_waveshaper(context, NoInput)},
//    };
//
//    static constexpr int iterations = 1;
//    for (int i = 0; i < iterations; ++i)
//    {
//        for (auto& example : examples)
//            if (example.skip == Skip::no) {
//                example.example->play(argc, argv);
//            }
//    }
//
//    for (auto& example : examples) {
//        delete example.example;
//    }
//
//    // device, context, and rendernode are circularly referenced, so break the cycle manually.
//    destinationNode.reset();
//    device->setDestinationNode(destinationNode);
//    context->setDestinationNode(destinationNode);
//    return EXIT_SUCCESS;

        int offline = 0;
        int rate = 44100;

        char *trackIds[] = {"track1"};
        int trackIdsLength = 1;

        ClipTrackMap trackMapping[] = {{"clip1", "track1"}};
        int trackMappingLength = 1;

        ClipPathMap pathMapping[] = {{"clip1", "/Users/qiaoqian/Desktop/test_file/户对门当.wav"}};
        int pathMappingLength = 1;
        char* hrtfPath = "/Users/qiaoqian/Desktop/project/LabSound/assets/hrtf";

        EditorInfo editorInfo(offline, rate, trackIds, trackIdsLength, trackMapping, trackMappingLength, pathMapping, pathMappingLength, hrtfPath);

        AudioEditor* editor = new AudioEditor();
        editor->init(editorInfo);
        Wait(1000);
//        for (int i = 1; i < 200; ++i){
//            float x = (i - 100) / 100.0;
//            editor->updateSourcePosition(x, 0.1, 0.1);
//            Wait(100);
//        }
//        Wait(8000);
        editor->addTrackEffect("track1", "Gain", "gain_node");
        editor->updateTrackEffectParam("track1", "gain_node", "gain", 0.5);
        LOG_INFO("effect added");
        Wait(3000);
        editor->addTrack("track2");
        editor->addClip("/Users/qiaoqian/Desktop/test_file/count_48000.wav", "clip2", "track2");
        std::string graphJson = editor->seriGraph();

        std::ofstream outputFile("/Users/qiaoqian/Desktop/graph.json");
        // 检查文件是否成功打开
        if (outputFile.is_open()) {
        // 写入字符串到文件
        outputFile << graphJson << std::endl;
        // 关闭文件
        outputFile.close();
        std::cout << "String written to file successfully." << std::endl;
        } else {
        std::cerr << "Error opening the file." << std::endl;
        }

        auto context = editor->getContext();
        context->start();
        Wait(10000);
    //    editor->updateSpeedAndPitch(1.0, 1.5);
    //    editor->removeTrack("track1");
    //    editor->setTrackVolume("track1", 0);
        {ContextRenderLock r(context.get(), "seek");
        context->seek(r,5.0);}
    //    editor->updateClipSchedule("clip1", 5);
        Wait(15000);
        Wait(8000);
        context->close();
        editor->~AudioEditor();
    //    editor->switchToSaveMode("/Users/qiaoqian/Desktop/writeFile.wav",0);
        return 0;
}
catch (const std::exception & e)
{
    std::cerr << "unhandled fatal exception: " << e.what() << std::endl;
    return EXIT_FAILURE;
}
