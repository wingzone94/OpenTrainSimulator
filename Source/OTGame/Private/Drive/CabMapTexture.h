#pragma once
#include "CabNavigation.h"
#include "NavTheme.h"
#include "Engine/Texture2D.h"
#include "Misc/Compression.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

// Local UFS archive, independently compressed RGB565 tiles. Keep at most
// four adjacent tiles resident. Rendering never needs a network connection.
struct FOTCabMap {
    struct Index {uint16 X,Y;uint32 Offset,Colour,Air;};
    static_assert(sizeof(Index)==16,"cab atlas index");
    struct Cell {int X=-1,Y=-1,Style=-1,Paint=-1;TArray<FColor> Pixels;};
    TArray<Index> Catalog;
    TUniquePtr<FArchive> Archive;
    Cell Cache[4];
    UTexture2D* Image=nullptr;
    bool Tried=false;
    int PreviousStyle=-1,PreviousPaint=-1;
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
    // Dusk palette. Weights are continuous, so anti-aliased map edges stay smooth.
    static FColor Night(int R,int G,int B,const ot::nav::TileInk& Ink){
        const auto V3=[](const ot::nav::Rgb& C){return FVector(C.r,C.g,C.b);};
        const auto Part=[](float V){return FMath::Clamp(V,0.f,1.f);};
        const float Water=Part((B-R)/52.f),Park=Part((G-FMath::Max(R,B))/26.f);
        const float Major=Part((R-B-22)/64.f),Street=Part((FMath::Min3(R,G,B)-238)/14.f);
        FVector C=V3(Ink.ground);
        C=FMath::Lerp(C,V3(Ink.street),Street);
        C=FMath::Lerp(C,V3(Ink.park),Park);
        C=FMath::Lerp(C,V3(Ink.major),Major);
        C=FMath::Lerp(C,V3(Ink.water),Water);
        return FColor(uint8(C.X),uint8(C.Y),uint8(C.Z),255);
    }
    const FColor* Tile(int X,int Y,int Style,const ot::nav::Theme& Theme){
        const int Paint=Style==0?Theme.key():0;
        const auto Ink=ot::nav::tileInk(Theme);
        auto& C=Cache[(X&1)+2*(Y&1)];
        if(C.X==X && C.Y==Y && C.Style==Style && C.Paint==Paint)return C.Pixels.GetData();
        C.X=X;C.Y=Y;C.Style=Style;C.Paint=Paint;C.Pixels.Reset();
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
                C.Pixels[i]=Style==1?FColor(Grey,Grey,Grey,255):Style==2?FColor(R,G,B,255):Night(R,G,B,Ink);
            }
            return C.Pixels.GetData();
        }
        return nullptr;
    }
    UTexture2D* Render(const ot::nav::View& Map,int Style,const ot::nav::Theme& Theme){
        if(!Map.rasterPath || !Open())return nullptr;
        if(Image && PreviousStyle==Style && PreviousPaint==Theme.key() && (LastPoint-Map.focus).length()<1.4 &&
            (LastAxis-Map.direction).length()<.002 && FMath::Abs(LastScale-Map.scale)<.015)return Image;
        constexpr int Fine=2,W=162*Fine,H=120*Fine;
        const auto P=Map.focus*(1./ot::nav::raster::pixel);
        const int Left=int(P.x-95.)/256,Top=int(-P.y-95.)/256;
        const FColor* Blocks[4]={};
        for(int j=0;j<2;++j)for(int i=0;i<2;++i)Blocks[i+2*j]=Tile(Left+i,Top+j,Style,Theme);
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
            const double X0=P.x-Left*256.-81.*Step.y+(84.-double(y)/Fine)*Step.x;
            const double Y0=-P.y-Top*256.-81.*Step.x-(84.-double(y)/Fine)*Step.y;
            for(int x=0;x<W;++x){
                // Fixed-point bilinear reading across the four resident tiles.
                const int u=int((X0+double(x)/Fine*Step.y)*16.),v=int((Y0+double(x)/Fine*Step.x)*16.);
                const int a=u>>4,b=v>>4,fu=u&15,fv=v&15;
                const auto Read=[&](int i,int j){
                    i=FMath::Clamp(i,0,511);j=FMath::Clamp(j,0,511);
                    auto* Block=Blocks[(i>>8)+2*(j>>8)];
                    return Block?Block[(j&255)*256+(i&255)]:FColor(27,24,46,255);
                };
                const FColor p=Read(a,b),q=Read(a+1,b),r=Read(a,b+1),s=Read(a+1,b+1);
                const int w0=(16-fu)*(16-fv),w1=fu*(16-fv),w2=(16-fu)*fv,w3=fu*fv;
                Buffer[y*W+x]=FColor(uint8((p.R*w0+q.R*w1+r.R*w2+s.R*w3)>>8),uint8((p.G*w0+q.G*w1+r.G*w2+s.G*w3)>>8),
                    uint8((p.B*w0+q.B*w1+r.B*w2+s.B*w3)>>8),255);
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
        PreviousStyle=Style;PreviousPaint=Theme.key();LastPoint=Map.focus;LastAxis=Map.direction;LastScale=Map.scale;
        return Image;
    }
};
