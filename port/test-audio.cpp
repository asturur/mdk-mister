// Identical stereo channels exercise the original interpolator as a reference
// for the mono fast path. Compare the final mix including panning and filtering.
#include "engine/audio/AudioDevice.h"
#include <cstdio>

using namespace Mdk::Engine::Audio;

static bool recordMix(int channels, const char* path)
{
    AudioDevice audio(Output::Muted);
    audio.Record(path);
    for (int rate : {6000, 11025, 13000, 20000, 48000}) {
        std::vector<float> pcm;
        for (int i = 0; i < 127; ++i)
            pcm.insert(pcm.end(), channels, float((37 * i) % 97 - 48) / 64.f);
        auto music = audio.Play(std::make_shared<Sound>(pcm, channels, rate, Looping::Forever),
                                .4f, 1.f, -.25f, Bus::Music);
        auto effect = audio.Play(std::make_shared<Sound>(pcm, channels, rate, Looping::Once),
                                 .6f, .75f, .3f);
        for (float pitch : {1.f, .25f, 1.137f, 3.f, .001f, 1.f}) {
            audio.Set(music, .4f, pitch, pitch > 1.f ? -.15f : .2f);
            audio.Update(512.f / 48000);
        }
        if (audio.IsPlaying(effect) || !audio.IsPlaying(music)) return false;
        audio.StopAll();
    }
    return true;
}

int main()
{
    if (!recordMix(1, "/tmp/mono.wav") || !recordMix(2, "/tmp/stereo.wav")) {
        std::fprintf(stderr, "Unexpected voice lifetime\n");
        return 1;
    }
}
