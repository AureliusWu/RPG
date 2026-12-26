#pragma once

#include "../../Source/RPG/SeaAudioCommon.h"
#include <windows.h>
#include <objbase.h>
#include <xaudio2.h>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "ole32.lib")

// Own the PCM until all XAudio2 voices have drained or been destroyed.
// Create, initialize and destroy on the same thread as the game loop.
class PreviewMixer
{
    IXAudio2* engine = nullptr;
    IXAudio2MasteringVoice* master = nullptr;
    std::array<IXAudio2SourceVoice*, SeaSound::Layers> loops{};
    std::array<float, SeaSound::Layers> layerGains{};
    std::array<float, SeaSound::EffectVoices> effectGains{};
    SeaSound::Balances balance;
    std::array<IXAudio2SourceVoice*, SeaSound::EffectVoices> effects{};
    std::unordered_map<std::string, std::vector<std::uint8_t>> cache;
    SeaSound::Picker picker;
    float gain = 1.f;
    bool ownsCOM = false;

    void shutdown()
    {
        for (auto& voice : effects)
        {
            if (voice) voice->DestroyVoice();
            voice = nullptr;
        }
        for (auto& voice : loops)
        {
            if (voice) voice->DestroyVoice();
            voice = nullptr;
        }
        if (master) master->DestroyVoice();
        if (engine) engine->Release();
        if (ownsCOM) CoUninitialize();
        balance = {}; layerGains = {}; effectGains = {};
        master = nullptr;
        engine = nullptr;
        ownsCOM = false;
        cache.clear();
        picker = {};
    }

    bool createVoice(IXAudio2SourceVoice** out, WORD channels)
    {
        WAVEFORMATEX fmt{};
        fmt.wFormatTag = WAVE_FORMAT_PCM;
        fmt.nChannels = channels;
        fmt.nSamplesPerSec = SeaSound::SampleRate;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = static_cast<WORD>(2 * channels);
        fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;
        return SUCCEEDED(engine->CreateSourceVoice(out, &fmt)) && SUCCEEDED((*out)->Start());
    }

    static bool idle(IXAudio2SourceVoice* voice)
    {
        XAUDIO2_VOICE_STATE state{};
        voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        return state.BuffersQueued == 0;
    }

public:
    PreviewMixer() = default;
    PreviewMixer(const PreviewMixer&) = delete;
    PreviewMixer& operator=(const PreviewMixer&) = delete;
    ~PreviewMixer() { shutdown(); }

    bool ready() const
    {
        return master && std::all_of(loops.begin(),loops.end(),[](auto* v){ return v && !idle(v); });
    }

    void init(const std::wstring& samplesFolder)
    {
        shutdown();
        ownsCOM = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        if (FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&master)))
        {
            shutdown();
            return; // A missing output device should not prevent gameplay.
        }
        for (auto& voice : loops)
        {
            if (!createVoice(&voice, 2)) { shutdown(); return; }
        }
        for (auto& voice : effects)
        {
            if (!createVoice(&voice, 1))
            {
                shutdown();
                return;
            }
        }
        master->SetVolume(gain);
        for (const auto& entry : SeaSound::Bank)
        {
            for (int i = 0; i < entry.Count; ++i)
            {
                const auto key = entry.Name(i);
                std::ifstream file(std::filesystem::path(samplesFolder) / (key + ".wav"),
                                   std::ios::binary | std::ios::ate);
                if (!file) continue;
                const std::streamoff size = file.tellg();
                if (size <= SeaSound::HeaderSize || size > SeaSound::Limit(SeaSound::StereoLoop(key))) continue;
                std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
                file.seekg(0);
                if (file.read(reinterpret_cast<char*>(bytes.data()), size) &&
                    SeaSound::Valid(bytes.data(), bytes.size(), SeaSound::StereoLoop(key)))
                    cache.emplace(key, std::move(bytes));
            }
        }
        for (const auto* id : SeaSound::Loops) play(id);
    }

    void play(const std::string& id)
    {
        if (!master) return;
        const auto clip = picker.Choose(id);
        const auto found = cache.find(clip.Name);
        if (found == cache.end()) return;
        const bool loop = SeaSound::StereoLoop(id);
        const int index = SeaSound::Layer(id);
        IXAudio2SourceVoice* voice = loop ? loops[index] : nullptr;
        if (loop && !idle(voice)) return;
        if (!loop)
        {
            for (size_t i=0; i<effects.size(); ++i)
                if (idle(effects[i])) { voice = effects[i]; effectGains[i] = clip.Gain; break; }
        }
        if (!voice) return;
        const auto& bytes = found->second;
        XAUDIO2_BUFFER buffer{};
        buffer.Flags = XAUDIO2_END_OF_STREAM;
        buffer.pAudioData = bytes.data() + SeaSound::HeaderSize;
        buffer.AudioBytes = static_cast<UINT32>(bytes.size() - SeaSound::HeaderSize);
        buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
        if (loop) layerGains[index] = clip.Gain;
        voice->SetVolume(clip.Gain * balance.Gain(index));
        voice->SubmitSourceBuffer(&buffer);
    }

    void volume(float value, int track=0, float dt=0.f, float score=.75f, float fx=1.f)
    {
        const float previous = balance.Effects;
        balance.Step(track, dt, score, fx);
        for (int i=0; i<SeaSound::Layers; ++i)
            if (loops[i]) loops[i]->SetVolume(balance.Gain(i)*layerGains[i]);
        if (previous!=balance.Effects) for (size_t i=0; i<effects.size(); ++i)
            if (effects[i]) effects[i]->SetVolume(balance.Effects*effectGains[i]);
        gain = value < 0.f ? 0.f : value > 1.f ? 1.f : value;
        if (master) master->SetVolume(gain);
    }
};
