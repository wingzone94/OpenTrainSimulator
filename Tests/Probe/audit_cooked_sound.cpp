// Private QA tool. Decode local UE4.27 Mac Ogg payloads using the engine's Vorbis library.
// Compiled separately from the game. No system audio or recording device is opened.
#include <vorbis/vorbisfile.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace fs=std::filesystem;
// Little-endian stereo signed PCM16. No resampling, gain changes or mixing.
// The optional destination must be new and outside the source assets.
static void writeLE(std::ostream& w,std::uint32_t n,int width) {
    for(int i=0;i<width;++i)w.put(static_cast<char>((n>>(8*i))&255));
}
static int check(const fs::path& file,const fs::path& wavRoot) {
    std::ifstream stream(file,std::ios::binary);
    std::string blob((std::istreambuf_iterator<char>(stream)),{});
    size_t begin=blob.find("OggS");
    if(begin==std::string::npos)return 2;
    FILE* input=fmemopen(blob.data()+begin,blob.size()-begin,"rb");
    if(!input)return 3;
    OggVorbis_File source{};
    if(ov_open(input,&source,nullptr,0)<0){fclose(input);return 4;}
    const auto* format=ov_info(&source,0);
    const auto declared=ov_pcm_total(&source,-1);
    if(!format || format->channels!=2 || format->rate!=44100 || declared<=0 || ov_streams(&source)!=1){
        ov_clear(&source);
        return 5;
    }
    std::ofstream wav;
    if(!wavRoot.empty()){
        if(declared>(std::numeric_limits<std::uint32_t>::max()-36)/4){ov_clear(&source);return 8;}
        wav.open(wavRoot/(file.stem().string()+".wav"),std::ios::binary);
        if(!wav){ov_clear(&source);return 9;}
        const auto bytes=static_cast<std::uint32_t>(declared*4);
        wav.write("RIFF",4);writeLE(wav,36+bytes,4);wav.write("WAVEfmt ",8);
        writeLE(wav,16,4);writeLE(wav,1,2);writeLE(wav,2,2);
        writeLE(wav,44100,4);writeLE(wav,44100*4,4);
        writeLE(wav,4,2);writeLE(wav,16,2);
        wav.write("data",4);writeLE(wav,bytes,4);
    }
    long peak=0;
    double power=0;
    long long length=0, saturated=0;
    int streamID=0;
    short buf[4096];
    for(;;){
        long n=ov_read(&source,reinterpret_cast<char*>(buf),sizeof(buf),0,2,1,&streamID);
        if(!n)break;
        if(n<0 || (n%4) || streamID){ov_clear(&source);return 6;}
        if(wav.is_open())wav.write(reinterpret_cast<const char*>(buf),n);
        length+=n/4;
        for(int i=0;i<n/2;++i){
            peak=std::max(peak,std::abs(long(buf[i])));
            saturated+=buf[i]==32767 || buf[i]==-32768;
            power+=double(buf[i])*buf[i];
        }
    }
    ov_clear(&source);
    if(wav.is_open()){
        wav.close();
        if(!wav)return 10;
    }
    if(length!=declared || !peak)return 7;
    std::cout<<file.stem().string()<<","<<blob.size()<<","<<length<<","<<length/44100.<<","
             <<20*std::log10(peak/32768.)<<","<<10*std::log10(power/(double(length)*2*32768*32768))
             <<","<<saturated<<"\n";
    return 0;
}
int main(int argc,char**argv) {
    if(argc!=2 && (argc!=4 || std::string(argv[2])!="--export-wav"))return 20;
    fs::path wavRoot;
    if(argc==4){
        wavRoot=fs::absolute(argv[3]).lexically_normal();
        if(!fs::is_directory(argv[1]) || fs::exists(wavRoot) ||
           fs::equivalent(fs::absolute(argv[1]),wavRoot.parent_path()) ||
           !fs::create_directory(wavRoot))return 22;
    }
    std::vector<fs::path> paths;
    for(const auto& entry:fs::directory_iterator(argv[1]))
        if(entry.path().extension()==".uexp")paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    std::cout<<"asset,uexp_bytes,frames_44100_stereo,seconds,peak_dBFS,rms_dBFS,at_rail_samples\n";
    for(const auto& path:paths)if(int result=check(path,wavRoot)){
        std::cerr<<path<<" failed sound check "<<result<<"\n";
        return result;
    }
    return paths.empty()?21:0;
}
