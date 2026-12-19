// Local, offline texture packer. Input must first pass station_art.py's manifest
// check. Each original CC BY-SA 4.0 image stays in an independent atlas slot,
// retaining the letters at hub stations and the transparent margins elsewhere.
// See docs/StationNumbers.md for attribution and rights of the input/output.
#include <png.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <vector>

namespace fs=std::filesystem;
using Byte=unsigned char;
constexpr int Sheet=1024, Width=1024, Height=1232, Step=10;
constexpr int TileX=128, TileY=144, MarginX=12, MarginY=10;
static_assert(7*TileY<=Sheet && 8*TileX<=Sheet);

static int pack(int id, const fs::path& path, std::vector<Byte>& out) {

    png_image image{};
    image.version=PNG_IMAGE_VERSION;
    const auto name=path.string();
    if (!png_image_begin_read_from_file(&image,name.c_str())) {
        std::cerr<<name<<" "<<image.message<<"\n";
        return 2;
    }
    if (image.width!=Width || image.height!=Height) {
        png_image_free(&image);
        return 3;
    }
    image.format=PNG_FORMAT_RGBA;
    std::vector<Byte> rgb(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image,nullptr,rgb.data(),0,nullptr))return 4;
    png_image_free(&image);
    const int left=id%8*TileX+MarginX, top=id/8*TileY+MarginY;
    // Average premultiplied colors at 10:1. Preserve the contrast at small HUD
    // sizes; the alpha-weighted filter avoids halos at the transparent edges.
    long long opacity=0;
    for (int y=0;y<Height;y+=Step)for (int x=0;x<Width;x+=Step) {
        std::array<int,4> sum{};
        for (int j=0;j<Step && y+j<Height;++j)for(int i=0;i<Step && x+i<Width;++i) {
            const Byte* px=rgb.data()+4*((y+j)*Width+x+i);
            const int a=px[3];
            for (int k=0;k<3;++k)sum[k]+=a*px[k];
            sum[3]+=a;
        }
        Byte* cell=out.data()+4*((top+y/Step)*Sheet+left+x/Step);
        for(int k=0;k<3;++k)
            cell[k]=sum[3]?Byte((sum[k]+sum[3]/2)/sum[3]):Byte(0);
        cell[3]=Byte((sum[3]+Step*Step/2)/(Step*Step));
        opacity+=cell[3];
    }
    if (opacity<1620000 || opacity>3250000)return 5;
    std::cout<<name<<" slot "<<left<<","<<top<<" opacity "<<opacity<<"\n";
    return 0;
}

int main(int argc,char** argv) {
    if (argc<3 || argc>58)return 1;
    std::vector<Byte> data(4*Sheet*Sheet,0);
    for (int id=0;id<argc-2;++id) {
        if(int error=pack(id,argv[2+id],data))return error;
    }
    png_image target{};
    target.version=PNG_IMAGE_VERSION;
    target.width=target.height=Sheet;
    target.format=PNG_FORMAT_RGBA;
    if(!png_image_write_to_file(&target,argv[1],0,data.data(),0,nullptr))return 6;
    png_image_free(&target);
    return 0;
}
