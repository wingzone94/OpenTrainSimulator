// Crop station symbols once at authoring time. No decoding in the frame loop.
// Usage: transfer_atlas OUTPUT CODE png... (1-64 pairs, images already verified).
#include <png.h>
#include <cstdint>
#include <cstring>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>

constexpr int Edge=512,Step=64,Count=64,Header=8+Count*8;
int main(int argc,char** argv) {
    if (argc<4 || argc>2+Count*2 || argc%2!=0)return 1;
    std::vector<unsigned char> out(Header+Edge*Edge*4,0);
    std::memcpy(out.data(),"OTTR0001",8);
    std::set<std::string> seen;
    for(int j=2;j<argc;j+=2) {
        const int slot=(j-2)/2;
        const std::string code=argv[j];
        if(code.size()<3 || code.size()>6 || !seen.insert(code).second ||
           code.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=std::string::npos)return 2;
        png_image image{};
        image.version=PNG_IMAGE_VERSION;
        if(!png_image_begin_read_from_file(&image,argv[j+1]))return 3;
        const int width=int(image.width),height=int(image.height);
        const bool JR=code[0]=='J';
        if(JR?(width!=1024 || height!=1232):(width!=height || width<48 || width>2048))return 4;
        image.format=PNG_FORMAT_BGRA;
        std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(image));
        if(!png_image_finish_read(&image,nullptr,pixels.data(),0,nullptr))return 5;
        png_image_free(&image);
        std::memcpy(out.data()+8+8*slot,code.c_str(),code.size());
        // Keep the coloured number square. The upper three-letter station
        // code is preserved in the source and credits, as for JO station art.
        const int left=JR?80:0,top=JR?280:0,span=JR?870:width;
        auto edge=[&](int n){return (n*span+24)/48;};
        int valid=0;
        for(int y=0;y<48;++y)for(int x=0;x<48;++x) {
            std::array<int,4> sum{};
            int count=0;
            for(int a=edge(y);a<edge(y+1);++a)for(int b=edge(x);b<edge(x+1);++b) {
                auto p=pixels.data()+4*((top+a)*width+b+left);
                for(int c=0;c<3;++c)sum[c]+=p[c]*p[3];
                sum[3]+=p[3];++count;
            }
            const int off=Header+4*((slot/8*Step+8+y)*Edge+slot%8*Step+8+x);
            for(int c=0;c<3;++c)out[off+c]=sum[3]?(sum[c]+sum[3]/2)/sum[3]:0;
            out[off+3]=(sum[3]+count/2)/count;
            if(out[off+3]>128)++valid;
        }
        if(valid<230)return 6;
        std::cout<<slot<<" "<<code<<" "<<valid<<" opaque samples\n";
    }
    std::ofstream dest(argv[1],std::ios::binary);
    dest.write(reinterpret_cast<const char*>(out.data()),out.size());
    dest.close();
    return dest.good()?0:7;
}
