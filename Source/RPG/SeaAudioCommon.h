#pragma once

#include "Core/TideScore.h"
#include <array>
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string>
#include <string_view>

// Same sample bank and mix for Unreal and the native preview.
namespace SeaSound
{
    inline constexpr int EffectVoices = 16;
    inline constexpr int SampleRate = 44100;
    inline constexpr int HeaderSize = 44;
    inline constexpr int Layers = tide::score::Count;
    // Two minutes per stereo cue, one minute per mono effect.
    inline constexpr int Limit(bool Stereo) { return HeaderSize + SampleRate * (Stereo ? 120 * 4 : 60 * 2); }
    inline constexpr auto Loops = tide::score::names;
    constexpr int Layer(std::string_view Id)
    {
        for(int i = 0; i < Layers; ++i) if(Id == Loops[i]) return i;
        return Layers;
    }
    constexpr bool StereoLoop(std::string_view Id) { return Layer(Id) < Layers; }

    struct Envelope
    {
        float Level = 0.f;

        float Step(bool Active, float Delta)
        {
            const float Seconds = std::clamp(Delta, 0.f, .1f);
            Level = std::clamp(Level + Seconds * (Active ? .63f : -.93f), 0.f, 1.f);
            return Level * Level * (3.f - 2.f * Level);
        }
    };

    // The continuous stems share one set of gain rules across engines.
    struct Balances
    {
        std::array<Envelope, Layers> Fade{};
        std::array<float, Layers> Level{1.f};
        float Effects = 1.f;
        void Step(int Track, float Delta, float Music, float FX)
        {
            Effects = std::clamp(FX, 0.f, 1.f);
            Level[0] = Effects * (Track > 0 ? .66f : 1.f);
            for (int i=1; i<Layers; ++i)
                Level[i] = std::clamp(Music, 0.f, 1.f) * Fade[i].Step(Track == i, Delta);
        }
        float Gain(int Index) const { return Index < Layers ? Level[Index] : Effects; }
    };

    struct Event
    {
        std::string_view Id;
        float Gain;
        int Count = 1;
        int CooldownMs = 50;

        std::string Name(int Variant) const
        {
            std::string Key(Id);
            if (Count > 1)
                Key += static_cast<char>('0' + Variant);
            return Key;
        }
    };

    inline constexpr Event Bank[] = {
        {"coast", .19f}, {"duel", .185f}, {"click", .30f, 1, 25}, {"start", .48f},
        {"swing", .38f, 3}, {"heavy", .47f}, {"hit", .60f, 3, 37},
        {"hurt", .47f, 2}, {"break", .54f}, {"parry", .63f, 2},
        {"roll", .34f}, {"heal", .36f}, {"cast", .38f}, {"blast", .52f},
        {"arrow", .34f}, {"step", .16f, 3, 85}, {"death", .47f},
        {"kill", .39f}, {"shrine", .42f}, {"seal", .45f}, {"roar", .53f},
        {"win", .52f}, {"pickup", .32f}, {"level", .45f},
        {"warning", .34f}, {"wave", .46f},
        {"harbor", .31f}, {"spire", .34f}, {"ebb", .34f}, {"flood", .34f},
        {"drag", .37f}, {"reeve", .47f}, {"pawl", .34f}, {"glass", .34f},
        {"peal", .47f}, {"fan", .35f}, {"lance", .39f},
        {"watch", .27f}, {"shore", .28f}, {"swell", .30f}
    };

    struct Clip
    {
        std::string Name;
        float Gain = 0;
    };

    class Picker
    {
        using Clock = std::chrono::steady_clock;
        std::array<int, std::size(Bank)> Next{};
        std::array<Clock::time_point, std::size(Bank)> Ready{};
    public:
        Clip Choose(std::string_view Id)
        {
            for (std::size_t i = 0; i < std::size(Bank); ++i)
            {
                const auto& Entry = Bank[i];
                if (Id != Entry.Id) continue;
                const auto Now = Clock::now();
                if (Now < Ready[i]) break; // A cleave can land several hits in one frame.
                Ready[i] = Now + std::chrono::milliseconds(Entry.CooldownMs);
                const int Variant = Next[i];
                Next[i] = (Variant + 1) % Entry.Count;
                return {Entry.Name(Variant), Entry.Gain};
            }
            return {};
        }
    };

    // Only accept the generator's canonical little-endian PCM16 layout.
    inline bool Valid(const std::uint8_t* Data, std::size_t Size, bool Stereo)
    {
        if (!Data || Size <= HeaderSize || Size > static_cast<std::size_t>(Limit(Stereo))) return false;
        const auto Word = [Data](int i) -> std::uint32_t { return Data[i] | (Data[i+1] << 8); };
        const auto DWord = [&Word](int i) { return Word(i) | (Word(i+2) << 16); };
        const unsigned Channels = Stereo ? 2u : 1u;
        return std::memcmp(Data, "RIFF", 4) == 0 && DWord(4) == Size - 8 &&
               std::memcmp(Data + 8, "WAVEfmt ", 8) == 0 && DWord(16) == 16 &&
               Word(20) == 1 && Word(22) == Channels && DWord(24) == SampleRate &&
               DWord(28) == SampleRate * Channels * 2 && Word(32) == Channels * 2 &&
               Word(34) == 16 && std::memcmp(Data + 36, "data", 4) == 0 &&
               DWord(40) == Size - HeaderSize && DWord(40) % (Channels * 2) == 0;
    }
}
