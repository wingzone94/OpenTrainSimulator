#include "MotorSynth.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace ot::audio;
static int pass=0,fail=0;
static void check(bool ok,const std::string& label){std::cout<<(ok?"PASS ":"FAIL ")<<label<<'\n';(ok?pass:fail)++;}
static double rms(const std::vector<int16_t>& a,size_t from,size_t to){
    double s=0;for(size_t i=from;i<to;++i)s+=double(a[i])*a[i];
    return std::sqrt(s/std::max<size_t>(1,to-from))/32768.;
}
// Energy at one pitch against the whole.
static double tone(const std::vector<int16_t>& a,size_t from,size_t n,double hz){
    double re=0,im=0,all=0;
    for(size_t i=0;i<n;++i){
        const double w=.5-.5*std::cos(6.283185307*i/n),x=a[from+i]*w,p=6.283185307*hz*i/MotorSynth::Rate;
        re+=x*std::cos(p);im+=x*std::sin(p);all+=x*x;
    }
    return 2.*(re*re+im*im)/std::max(1.,all*n);
}
static void save(const std::string& path,const std::vector<int16_t>& a){
    std::ofstream f(path,std::ios::binary);
    auto put=[&](uint32_t v,int n){f.write(reinterpret_cast<const char*>(&v),n);};
    const uint32_t bytes=uint32_t(a.size()*2);
    f.write("RIFF",4);put(36+bytes,4);f.write("WAVEfmt ",8);put(16,4);put(1,2);put(1,2);
    put(MotorSynth::Rate,4);put(MotorSynth::Rate*2,4);put(2,2);put(16,2);f.write("data",4);put(bytes,4);
    f.write(reinterpret_cast<const char*>(a.data()),bytes);
}
int main(int argc,char** argv){
    for(int i=0;i<int(ot::data::TrainSeries::Count);++i)
        check(motorVoice(ot::data::TrainSeries(i))>=0,"series "+std::to_string(i)+" has a voice");
    for(int k=0;k<VoiceCount;++k){
        const auto& set=motorVoices[k];
        const std::string name=set.name;
        check(set.count>=8 && set.count<=MotorSynth::MaxLines,name+" line count "+std::to_string(set.count));
        MotorSynth m;
        m.voice=k;m.level=.6f;m.cabin=true;
        std::vector<int16_t> out;
        // 0-90 km/h under power, 10 s coasting, then braking to a stand,
        // with the uneven frames of a game.
        const float up=36.f,coast=46.f,end=76.f;
        std::vector<size_t> marks;
        for(int frame=0;;++frame){
            const float t=float(out.size())/MotorSynth::Rate;
            if(t>=end+3.f)break;
            m.kmh=t<up?90.f*t/up:t<coast?90.f:std::max(0.f,90.f*(1.f-(t-coast)/(end-coast)));
            m.torque=t<up?1.f:t<coast?0.f:t<end?.7f:0.f;
            const int n=MotorSynth::Rate*(frame%5==0?31:14)/1000;
            const size_t at=out.size();out.resize(at+n);m.render(out.data()+at,n);
        }
        auto at=[&](float s){return size_t(s*MotorSynth::Rate);};
        int peak=0,step=0;
        for(size_t i=1;i<out.size();++i){peak=std::max(peak,std::abs(int(out[i])));step=std::max(step,std::abs(int(out[i])-out[i-1]));}
        double loud=0;for(int s=2;s<36;++s)loud=std::max(loud,rms(out,at(s),at(s+1)));
        const double rolling=rms(out,at(up+3),at(coast-1)),rest=rms(out,at(end+2),out.size());
        std::cout<<name<<" loudest "<<loud<<" coasting "<<rolling<<" peak "<<peak<<" step "<<step<<'\n';
        check(loud>.02 && loud<.2 && peak<30000,name+" level");
        check(step<13000,name+" has no jump");
        check(rest<.0008,name+" silent at a stand");
        check(rolling<loud,name+" quieter when coasting");
        // Constant speed: the strongest measured line really sounds.
        MotorSynth c;c.voice=k;c.level=.8f;c.cabin=false;c.torque=1.f;
        const float v=std::min(highest[k]-1.f,40.f);
        c.kmh=v;
        std::vector<int16_t> hold(MotorSynth::Rate*3);c.render(hold.data(),int(hold.size()));
        ToneNow best;for(int i=0;i<set.count;++i){const auto n=toneAt(toneLines[set.first+i],v,lowest[k],highest[k]);if(n.level>best.level)best=n;}
        double got=0;for(double d=-2;d<=3;d+=.5)got=std::max(got,tone(hold,MotorSynth::Rate*2,MotorSynth::Rate/2,best.hz+d));
        check(got>.03,name+" sounds its "+std::to_string(int(best.hz))+" Hz line");
        if(argc>1)save(std::string(argv[1])+"/"+name+".wav",out);
    }
    MotorSynth swap;
    swap.voice=0;swap.level=1.f;swap.kmh=40.f;swap.torque=1.f;
    std::vector<int16_t> a(44100);swap.render(a.data(),44100);
    swap.voice=1;swap.render(a.data(),44100);
    int jump=0;for(size_t i=1;i<a.size();++i)jump=std::max(jump,std::abs(int(a[i])-a[i-1]));
    check(jump<15000,"change of train has no click");
    swap.voice=-1;swap.render(a.data(),44100);
    check(rms(a,30000,44100)==0.,"no voice is silence");
    std::cout<<pass<<" passed, "<<fail<<" failed\n";
    return fail?1:0;
}
