#pragma once
#include "AudioDevice.h"
#include <cstdio>

// Raw pictures and raw mixed sound of the offline film mode (CheckFilm.inl).
struct FOTFilmTape final : ISubmixBufferListener {
    int wanted=0,kept=0,warmup=0,rest=0,width=0,height=0,channels=0,hz=0;
    int64 samples=0;
    bool rolling=false,failed=false;
    bool open(const char* pipe,const char* sound) {
        video=std::fopen(pipe,"wb");
        audio=std::fopen(sound,"wb");
        return video && audio;
    }
    void close() {
        rolling=false;
        if(video)std::fclose(video);
        if(audio)std::fclose(audio);
        video=audio=nullptr;
    }
    void picture(int w,int h,const TArray<FColor>& pixels) {
        if(!rolling || !video || kept>=wanted)return;
        if(!width){width=w;height=h;}
        const size_t count=size_t(w)*size_t(h);
        if(w!=width || h!=height || size_t(pixels.Num())<count ||
           std::fwrite(pixels.GetData(),4,count,video)!=count){failed=true;return;}
        ++kept;
    }
    void OnNewSubmixBuffer(const USoundSubmix*,float* data,int32 count,int32 chans,const int32 rate,double) override {
        if(!audio)return;
        channels=chans;hz=rate;samples+=count;
        std::fwrite(data,sizeof(float),size_t(count),audio);
    }
    ~FOTFilmTape(){close();}
private:
    std::FILE* video=nullptr;
    std::FILE* audio=nullptr;
};
