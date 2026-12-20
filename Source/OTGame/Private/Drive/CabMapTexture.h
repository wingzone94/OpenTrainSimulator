#pragma once
#include "CabNavigation.h"
#include "Engine/Texture2D.h"
#include "Misc/Compression.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

// Local UFS archive, independently compressed RGB565 tiles. Keep at most
// four adjacent tiles resident. Rendering never needs a network connection.
struct FOTCabMap {
    struct Index {uint16 X,Y;uint32 Offset,Colour,Air;};
    static_assert(sizeof(Index)==16,"cab atlas index");
    struct Cell {int X=-1,Y=-1,Style=-1;TArray<FColor> Pixels;};
    TArray<Index> Catalog;
    TUniquePtr<FArchive> Archive;
    Cell Cache[4];
    UTexture2D* Image=nullptr;
    bool Tried=false;
    int PreviousStyle=-1;
    ot::rail::XY LastPoint,LastAxis;
    double LastScale=0.;
    ~FOTCabMap(){if(Image)Image->RemoveFromRoot();}
    bool Open(){
        if(Tried)return Catalog.Num()>0;
        Tried=true;
        const auto File=FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Routes/CabMap.bin"));
        Archive.Reset(IFileManager::Get().CreateFileReader(*File));
        if(!Archive || Archive->TotalSize()<8)return false;
        uint32 Header[2]={};Archive->Serialize(Header,8);
        if(Header[0]!=0x324d544f || !Header[1] || Header[1]>8192 || Archive->TotalSize()<8+int64(Header[1])*16)return false;
        Catalog.SetNumUninitialized(Header[1]);
        Archive->Serialize(Catalog.GetData(),Catalog.Num()*16);
        if(Archive->IsError()){Catalog.Reset();return false;}
        return true;
    }
    const FColor* Tile(int X,int Y,int Style){
        auto& C=Cache[(X&1)+2*(Y&1)];
        if(C.X==X && C.Y==Y && C.Style==Style)return C.Pixels.GetData();
        C.X=X;C.Y=Y;C.Style=Style;C.Pixels.Reset();
        for(const auto& Row:Catalog)if(Row.X==X && Row.Y==Y){
            const bool Photo=Style==2 && Row.Air>0;
            const int64 At=int64(Row.Offset)+(Photo?Row.Colour:0);
            const uint32 Size=Photo?Row.Air:Row.Colour;
            if(!Size || Size>200000 || At+Size>Archive->TotalSize())return nullptr;
            TArray<uint8> Data;Data.SetNumUninitialized(Size);
            Archive->Seek(At);Archive->Serialize(Data.GetData(),Size);
            TArray<uint16> RGB;RGB.SetNumUninitialized(65536);
            if(Archive->IsError() || !FCompression::UncompressMemory(NAME_Zlib,RGB.GetData(),131072,Data.GetData(),Size))return nullptr;
            C.Pixels.SetNumUninitialized(65536);
            for(int i=0;i<65536;++i){
                const int V=RGB[i],R=(V>>11)*255/31,G=((V>>5)&63)*255/63,B=(V&31)*255/31;
                const int Grey=(54*R+183*G+19*B)/256;
                C.Pixels[i]=Style==1?FColor(Grey,Grey,Grey,255):FColor(R,G,B,255);
            }
            return C.Pixels.GetData();
        }
        return nullptr;
    }
    UTexture2D* Render(const ot::nav::View& Map,int Style){
        if(!Map.rasterPath || !Open())return nullptr;
        if(Image && PreviousStyle==Style && (LastPoint-Map.focus).length()<.7 &&
            (LastAxis-Map.direction).length()<.002 && FMath::Abs(LastScale-Map.scale)<.015)return Image;
        constexpr int W=162,H=120;
        const auto P=Map.focus*(1./ot::nav::raster::pixel);
        const int Left=int(P.x-95.)/256,Top=int(-P.y-95.)/256;
        const FColor* Blocks[4]={};
        for(int j=0;j<2;++j)for(int i=0;i<2;++i)Blocks[i+2*j]=Tile(Left+i,Top+j,Style);
        if(!Blocks[(int(P.x)/256-Left)+2*(int(-P.y)/256-Top)])return nullptr;
        if(!Image){
            Image=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
            if(!Image)return nullptr;
            Image->AddToRoot();Image->NeverStream=true;Image->SRGB=true;
            Image->Filter=TF_Bilinear;Image->AddressX=TA_Clamp;Image->AddressY=TA_Clamp;
        }
        auto* Buffer=new FColor[W*H];
        const auto Step=Map.direction*(Map.scale/ot::nav::raster::pixel);
        for(int y=0;y<H;++y){
            const double X0=P.x-Left*256.-81.*Step.y+(84.-y)*Step.x;
            const double Y0=-P.y-Top*256.-81.*Step.x-(84.-y)*Step.y;
            for(int x=0;x<W;++x){
                const int a=int(X0+x*Step.y),b=int(Y0+x*Step.x);
                auto* Block=Blocks[(a>>8)+2*(b>>8)];
                Buffer[y*W+x]=Block?Block[(b&255)*256+(a&255)]:FColor(26,48,60,255);
            }
        }
        if(PreviousStyle<0){
            auto& Bulk=Image->PlatformData->Mips[0].BulkData;
            FMemory::Memcpy(Bulk.Lock(LOCK_READ_WRITE),Buffer,W*H*4);
            Bulk.Unlock();Image->UpdateResource();delete[] Buffer;
        }else{
            auto* Area=new FUpdateTextureRegion2D(0,0,0,0,W,H);
            Image->UpdateTextureRegions(0,1,Area,W*4,4,reinterpret_cast<uint8*>(Buffer),
                [](uint8* Pixels,const FUpdateTextureRegion2D* Region){delete[] reinterpret_cast<FColor*>(Pixels);delete Region;});
        }
        PreviousStyle=Style;LastPoint=Map.focus;LastAxis=Map.direction;LastScale=Map.scale;
        return Image;
    }
};
