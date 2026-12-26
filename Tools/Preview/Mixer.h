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
    IXAudio2SourceVoice* ambience = nullptr;
    IXAudio2SourceVoice* music = nullptr;
    SeaSound::Envelope score;
    float scoreGain = 0.f;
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
        if (ambience) ambience->DestroyVoice();
        if (music) music->DestroyVoice();
        if (master) master->DestroyVoice();
        if (engine) engine->Release();
        if (ownsCOM) CoUninitialize();
        ambience = music = nullptr;
        score = {}; scoreGain = 0;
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

    bool ready() const { return master && !idle(ambience); }

    void init(const std::wstring& samplesFolder)
    {
        shutdown();
        ownsCOM = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        if (FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&master)) ||
            !createVoice(&ambience, 2) || !createVoice(&music, 2))
        {
            shutdown();
            return; // A missing output device should not prevent gameplay.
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
                if (size <= SeaSound::HeaderSize || size > 16 * 1024 * 1024) continue;
                std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
                file.seekg(0);
                if (file.read(reinterpret_cast<char*>(bytes.data()), size) &&
                    SeaSound::Valid(bytes.data(), bytes.size(), SeaSound::StereoLoop(key)))
                    cache.emplace(key, std::move(bytes));
            }
        }
        play("coast");
        play("duel");
    }

    void play(const std::string& id)
    {
        if (!master) return;
        const auto clip = picker.Choose(id);
        const auto found = cache.find(clip.Name);
        if (found == cache.end()) return;
        const bool loop = SeaSound::StereoLoop(id);
        IXAudio2SourceVoice* voice = id == "duel" ? music : loop ? ambience : nullptr;
        if (loop && !idle(voice)) return;
        if (!loop)
        {
            for (auto* effect : effects)
                if (idle(effect)) { voice = effect; break; }
        }
        if (!voice) return;
        const auto& bytes = found->second;
        XAUDIO2_BUFFER buffer{};
        buffer.Flags = XAUDIO2_END_OF_STREAM;
        buffer.pAudioData = bytes.data() + SeaSound::HeaderSize;
        buffer.AudioBytes = static_cast<UINT32>(bytes.size() - SeaSound::HeaderSize);
        buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
        if (voice == music) scoreGain = clip.Gain;
        voice->SetVolume(voice == music ? 0.f : clip.Gain);
        voice->SubmitSourceBuffer(&buffer);
    }

    void volume(float value, bool duel=false, float dt=0.f)
    {
        if (music) music->SetVolume(score.Step(duel, dt) * scoreGain);
        gain = value < 0.f ? 0.f : value > 1.f ? 1.f : value;
        if (master) master->SetVolume(gain);
    }
};
