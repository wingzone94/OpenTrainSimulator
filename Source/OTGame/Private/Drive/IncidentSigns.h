#pragma once
#include "IncidentIcon.h"
#include "Engine/Texture2D.h"

// The moving pictogram on screen, at its exact size. A picture is made when it
// is first due, so one loop costs one small texture at a time and the next none.
class FOTIncidentSigns {
public:
    UTexture2D* At(int Kind,int Pixels,double Seconds) {
        if(Kind<0 || Kind>=ot::incident::IconKinds || Pixels<8 || Pixels>512)return nullptr;
        if(Kind!=Shown || Pixels!=Size) {
            for(auto*& Old:Made)if(Old){Old->RemoveFromRoot();Old=nullptr;}
            Shown=Kind;Size=Pixels;
        }
        const int Frame=ot::incident::iconFrame(Seconds);
        if(Made[Frame])return Made[Frame];
        UTexture2D* Sign=UTexture2D::CreateTransient(Pixels,Pixels,PF_B8G8R8A8);
        if(!Sign)return nullptr;
        Sign->AddToRoot();Sign->NeverStream=true;Sign->SRGB=true;
        Sign->Filter=TF_Bilinear;Sign->AddressX=TA_Clamp;Sign->AddressY=TA_Clamp;
        const auto Cover=ot::incident::iconPicture(Kind,Pixels,float(Frame)/ot::incident::IconFrames);
        auto& Bulk=Sign->PlatformData->Mips[0].BulkData;
        auto* Out=reinterpret_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
        for(size_t I=0;I<Cover.size();++I)Out[I]=FColor(255,255,255,Cover[I]);
        Bulk.Unlock();Sign->UpdateResource();
        Made[Frame]=Sign;
        return Sign;
    }
private:
    UTexture2D* Made[ot::incident::IconFrames]={};
    int Shown=-1,Size=0;
};
