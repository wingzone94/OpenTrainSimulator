// Class labels and destination boards. PhotoFleet's 11x11 class glyphs
// and the Shonan destination masks are read left to right.
void FOTFleet::UpdateClassPanels(const ot::sim::Simulation& Sim,bool Preview){
    namespace ex=ot::game::expansion;
    const int64 Call=Preview?0:int64(Sim.currentSnapshot().callIndex);
    if(Call!=PanelCall){
        PanelCall=Call;
        const std::string_view Name=ex::sotokyu(RunRoute)?
            (Preview?(ex::sotetsuLimited(RunNote)?"特急":"各駅停車"):
                ex::connectionClass(RunRoute,RunNote,Sim.service(),std::size_t(Call))):
            (std::string_view(RunNote)=="od_trial"?"急行":"各駅停車");
        const bool Shonan=ex::shonanTrialRoute(RunRoute);
        const int32 Kind=Shonan?4+int32(RunRoute)-int32(ex::Route::ShonanTakasakiOdawara):Name=="特急"?0:Name=="急行"?1:Name=="快速"?2:3;
        if(Kind!=PanelKind){
            PanelKind=Kind;
            static constexpr uint16 Glyphs[][11]={
                {0x110,0x110,0x77e,0x510,0x51f,0x120,0x7ff,0x122,0x322,0x521,0x126}, // 特
                {0x100,0x3f8,0x408,0x010,0x3fe,0x002,0x3fe,0x002,0x3fe,0x148,0x52b}, // 急
                {0x100,0x23e,0x400,0x100,0x2ff,0x610,0x210,0x210,0x210,0x210,0x230}, // 行
                {0x210,0x27e,0x254,0x654,0x65f,0x210,0x218,0x228,0x244,0x282,0x301}, // 快
                {0x010,0x4ff,0x010,0x47e,0x052,0x07e,0x610,0x239,0x254,0x290,0x4ff}, // 速
                {0x080,0x1fc,0x204,0x148,0x030,0x0cc,0x703,0x1fc,0x104,0x104,0x1fc}, // 各
                {0x110,0x2ff,0x444,0x47c,0x144,0x1ff,0x181,0x17c,0x110,0x110,0x130}, // 停
                {0x020,0x020,0x020,0x124,0x122,0x222,0x221,0x421,0x020,0x020,0x0e0}, // 小
                {0x7ff,0x421,0x421,0x421,0x421,0x7ff,0x421,0x421,0x421,0x421,0x7ff}, // 田
                {0x3ff,0x210,0x220,0x2fe,0x282,0x2fe,0x282,0x2fe,0x254,0x493,0x430}, // 原
                {0x020,0x7ff,0x000,0x1fc,0x104,0x1fc,0x7ff,0x401,0x5fd,0x505,0x5fb}, // 高
                {0x208,0x23e,0x214,0x56b,0x540,0x57f,0x542,0x57a,0x7ea,0x07a,0x006}, // 崎
                {0x4ff,0x200,0x07e,0x042,0x67e,0x200,0x224,0x218,0x2ff,0x300,0x4ff}, // 逗
                {0x3fe,0x004,0x008,0x010,0x020,0x7ff,0x020,0x020,0x020,0x020,0x0e0}, // 子
                {0x020,0x7ff,0x401,0x1fc,0x020,0x020,0x7ff,0x020,0x020,0x020,0x0e0}, // 宇
                {0x21f,0x729,0x229,0x7ca,0x10a,0x3c9,0x649,0x3c9,0x24e,0x3c8,0x248}, // 都
                {0x020,0x7ff,0x401,0x1fc,0x104,0x1fc,0x020,0x3fe,0x202,0x202,0x3fe}  // 宮
            };
            static constexpr int32 FirstGlyph[]={0,1,3,5,7,10,12,14};
            static constexpr int32 Length[]={2,2,2,2,3,2,2,3};
            const int32 Letters=Length[Kind];
            const FLinearColor Colours[]={{.72f,.16f,.01f},{.59f,.025f,.02f},{.01f,.32f,.18f},{.016f,.09f,.38f}};
            for(auto& Panel:ClassPanels){
                if(!Attachments.IsValidIndex(Panel.Anchor))continue;
                if(!Panel.Plate){
                    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
                    auto* Source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/OT/Materials/M_OT_PBR_Master.M_OT_PBR_Master"));
                    if(!Cube || !Source){++Missing;continue;}
                    auto MakePart=[&](USceneComponent* Parent){
                        auto* Part=NewObject<UInstancedStaticMeshComponent>(Scene);
                        Part->SetupAttachment(Parent);
                        Part->SetStaticMesh(Cube);
                        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                        Part->SetCanEverAffectNavigation(false);
                        Part->SetCastShadow(false);
                        Part->SetCullDistances(7500,11000);
                        Part->SetMaterial(0,UMaterialInstanceDynamic::Create(Source,Part));
                        Part->RegisterComponent();
                        return Part;
                    };
                    Panel.Plate=MakePart(Root);
                    Panel.Letters=MakePart(Panel.Plate);
                }
                auto Paint=[](UInstancedStaticMeshComponent* Part,FLinearColor Ink,float Glow){
                    if(auto* Mid=::Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0))){
                        Mid->SetVectorParameterValue(TEXT("Tint"),Ink*.25f);
                        Mid->SetVectorParameterValue(TEXT("EmissiveColor"),Ink);
                        Mid->SetScalarParameterValue(TEXT("EmissiveStrength"),Glow);
                    }
                };
                Paint(Panel.Plate,Shonan?FLinearColor(.004f,.006f,.009f):Colours[Kind],.85f);
                Paint(Panel.Letters,Shonan && Panel.Width<100.f?FLinearColor(1.f,.33f,.03f):FLinearColor::White,2.1f);
                Panel.Plate->ClearInstances();
                Panel.Plate->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,
                    FVector(.004f,Panel.Width*.01f,Panel.Height*.01f)));
                Panel.Letters->ClearInstances();
                const float Step=FMath::Min(Panel.Width/(13.f*Letters+1.f),Panel.Height/14.f);
                TArray<FTransform> Runs;
                for(int32 Letter=0;Letter<Letters;++Letter)for(int32 Row=0;Row<11;++Row){
                    const uint16 Bits=Glyphs[FirstGlyph[Kind]+Letter][Row];
                    for(int32 Col=0;Col<11;++Col){
                        if(!(Bits&(1u<<(10-Col))))continue;
                        const int32 Start=Col;
                        while(Col<10 && (Bits&(1u<<(9-Col))))++Col;
                        // PhotoFleet's image-right axis becomes negative Y in the game.
                        const float Lateral=(5.f+6.5f*(Letters-1)-13.f*Letter-.5f*(Start+Col))*Step;
                        Runs.Emplace(FQuat::Identity,FVector(.34f,Lateral,(5-Row)*Step),
                            FVector(.002f,(Col-Start+.96f)*Step*.01f,.0096f*Step));
                    }
                }
                Panel.Letters->AddInstances(Runs,false);
                Panel.Plate->SetVisibility(true,true);
            }
        }
    }
    for(auto& Panel:ClassPanels){
        if(!Panel.Plate || !Attachments.IsValidIndex(Panel.Anchor))continue;
        const auto& A=Attachments[Panel.Anchor];
        FTransform Face;
        if(A.Batch->GetInstanceTransform(A.Index,Face,false)){
            Panel.Plate->SetRelativeTransform(Panel.Offset*Face);
        }
    }
}
