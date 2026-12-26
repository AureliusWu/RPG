// MSVC x64. Exercise the same PCM validator, fade logic and XAudio2 voices
// as the native preview. This test never changes the system volume.
#include "../Tools/Preview/Mixer.h"
#include <cstdio>
#include <cmath>

int main(int argc, char** argv)
{
    const std::filesystem::path root(argc>1?argv[1]:"Content/Audio/samples");
    using namespace SeaSound;
    size_t count=0;
    for(const auto& e:Bank)for(int i=0;i<e.Count;i++)
    {
        const std::string key=e.Name(i);
        std::ifstream input(root/(key+".wav"),std::ios::binary);
        if(!input){std::fprintf(stderr,"Missing %s\n",key.c_str());return 1;}
        std::vector<uint8_t> pcm((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
        if(!Valid(pcm.data(),pcm.size(),StereoLoop(key))||
            Valid(pcm.data(),pcm.size()-1,StereoLoop(key))||
            Valid(pcm.data(),pcm.size(),!StereoLoop(key))){
            std::fprintf(stderr,"PCM format mismatch: %s\n",key.c_str());return 1;
        }
        if(key=="duel"&&pcm.size()!=HeaderSize+3386880*4)return 1;
        if(key=="shore"&&pcm.size()!=HeaderSize+98*SampleRate*4)return 1;
        if(key=="watch"&&pcm.size()!=HeaderSize+96*SampleRate*4)return 1;
        if(key=="swell"&&pcm.size()!=HeaderSize+90*SampleRate*4)return 1;
        ++count;
    }
    if(count!=48)return 1;
    Balances layers;
    for(int k=1;k<Layers;++k){
        for(int i=0;i<120;++i)layers.Step(k,1.f/60,.65f,0);
        if(layers.Gain(k)!=.65f||layers.Gain(0)!=0||layers.Gain(Layers)!=0)return 1;
        for(int j=1;j<Layers;++j)if(j!=k&&layers.Gain(j)!=0)return 1;
    }
    layers.Step(3,.01f,0,1);
    if(layers.Gain(3)!=0||layers.Gain(0)<=0||layers.Gain(Layers)!=1)return 1;
    Envelope volume;
    float last=0;
    for(int i=0;i<180;i++)
    {
        const float now=volume.Step(i<100,1.f/60);
        if(now<0||now>1||(i>=100?now>last:now<last))return 1;
        if((i==99&&now!=1)||(i==179&&now!=0))return 1;
        last=now;
    }
    std::printf("Validated %zu PCM files and independent volumes, %d looping voices and fades.\n",count,Layers);
    PreviewMixer mixer;
    mixer.volume(0);
    mixer.init(root.wstring());
    if(!mixer.ready()){
        std::puts("Cannot exercise live voices without an XAudio2 endpoint.");return 2;
    }
    for(int i=0;i<Layers*50;++i){
        mixer.volume(0,(i/50)%Layers,1.f/60,.74f,(i%27)/26.f);
        if(i%7==0)mixer.play(std::string(Bank[(i/7)%std::size(Bank)].Id));
        Sleep(3);
    }
    if(!mixer.ready())return 1;
    std::puts("Muted XAudio2 smoke passed.");
    return 0;
}
