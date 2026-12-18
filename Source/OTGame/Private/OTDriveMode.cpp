#include "OTDriveMode.h"
#include "Drive/OTWorld.h"
#if OT_WITH_BVE
#include "Drive/SelectScenario.h"
#include "IOTBve.h"
#include "Modules/ModuleManager.h"
#endif
#include "Drive/RunSession.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "Sim/OTHudModel.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

namespace {
FString U(const std::string& Text) { return UTF8_TO_TCHAR(Text.c_str()); }
std::string Bytes(const TArray<uint8>& Data) {
    return Data.Num() ? std::string(reinterpret_cast<const char*>(Data.GetData()),Data.Num()) : std::string();
}
}

struct FOTDrive {
    std::unique_ptr<ot::game::RunSession> Run;
    FOTWorld World;
    uint64 Generation = 0;
    int Index = 0, View = 0, Gallery = -1;
    float Angle = -.75f, Radius = 1730;
    FString Status;
    double LastTime = 0;
    bool HasFocus = true;

    void Switch(int Next) {
        using namespace ot::data;
        TArray<uint8> File;
        const TCHAR* Name = Next ? TEXT("Data/Routes/yokosuka_sobu_network.json") : TEXT("Data/Slice/kurihama_zushi_slice.json");
        Status = TEXT("路線を読み込めません");
        if (!FFileHelper::LoadFileToArray(File, *FPaths::Combine(FPaths::ProjectDir(),Name))) return;
        auto Pack = std::make_shared<ScenarioBundle>();
        std::vector<Diagnostic> Errors;
        const auto Json = Bytes(File);
        if (!loadScenarioBundleFromJson(Json,*Pack,Errors) || !validateScenarioBundle(*Pack).ok) return;
        const size_t Slot = Next ? Next-1 : 0;
        if (Slot >= Pack->services.size()) return;
        auto Candidate = ot::game::RunSession::start(Pack,sha256Hex(Json),Pack->services[Slot].id,
            TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower()));
        if (!Candidate) return;
        Run.swap(Candidate);
        ++Generation;
        Index = Next;
        Gallery = -1;
        Status.Empty();
    }

    void Import() {
#if OT_WITH_BVE
        using namespace ot::bve;
        std::string Choice;
        if (!OTLocal::Pick(Choice)) return;
        const FString File = U(Choice);
        auto* Bve = FModuleManager::LoadModulePtr<IOTBve>(TEXT("OTBve"));
        Status = TEXT("BVE 取込不可");
        if (!Bve) return;
        ImportRequest Request;
        Request.rootDirectoryPath = TCHAR_TO_UTF8(*FPaths::GetPath(File));
        Request.scenarioRelativePath = TCHAR_TO_UTF8(*FPaths::GetCleanFilename(File));
        auto Result = Bve->Import(Request);
        if (Result.status != ImportStatus::Ready || !Result.candidate) {
            Status = Result.status==ImportStatus::PreviewOnly ? TEXT("プレビュー専用") : TEXT("取込拒否");
            if (!Result.diagnostics.empty()) {
                const auto& Error = Result.diagnostics.back();
                Status += FString::Printf(TEXT("  %s %d:%d %s  %s"),*U(Error.span.relativePath),
                    int(Error.span.line),int(Error.span.column),*U(Error.code),*U(Error.remediation));
            }
            return;
        }
        auto Pack = std::make_shared<ot::data::ScenarioBundle>(std::move(*Result.candidate));
        auto Candidate = ot::game::RunSession::start(Pack,Result.parserVersion+"-"+Result.sourceHash,
            "local_service",TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower()));
        if (!Candidate) return;
        Run.swap(Candidate);
        ++Generation;
        Index = -1;
        Gallery = -1;
        Status = TEXT("BVE  仮の性能曲線・時刻・形状");
#else
        Status = TEXT("BVE 無効");
#endif
    }

    void FileAction(bool Save, bool Play) {
        const auto& Id = Run->state().service().id;
        const auto Folder = FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"));
        const auto Path = FPaths::Combine(Folder,U(Id)+TEXT(".otrun"));
        Status = TEXT("記録を使用できません");
        if (Save) {
            const auto Text = Run->save();
            if (Text.empty() || Text.size()>64*1024*1024) return;
            IFileManager::Get().MakeDirectory(*Folder,true);
            const auto Temp = Path+TEXT(".tmp");
            TArray<uint8> Buffer;
            Buffer.Append(reinterpret_cast<const uint8*>(Text.data()),int32(Text.size()));
            if (FFileHelper::SaveArrayToFile(Buffer,*Temp) && IFileManager::Get().Move(*Path,*Temp,true))
                Status = TEXT("保存しました");
            return;
        }
        TArray<uint8> File;
        if (IFileManager::Get().FileSize(*Path)>64*1024*1024 || !FFileHelper::LoadFileToArray(File,*Path)) return;
        auto Candidate = ot::game::RunSession::open(Run->pack(),Run->hash(),Id,Bytes(File),Play);
        if (!Candidate) return;
        Run.swap(Candidate);
        ++Generation;
        Status = Play ? TEXT("リプレイ") : TEXT("再開しました");
    }
};

AOTDriveMode::AOTDriveMode() {
    DefaultPawnClass = nullptr;
    HUDClass = AOTDriveHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}

void AOTDriveMode::BeginPlay() {
    Super::BeginPlay();
    Drive = MakeShared<FOTDrive>();
    Drive->Switch(0);
    Drive->World.Init(GetWorld());
    Camera = GetWorld()->SpawnActor<ACameraActor>();
    if (auto* PC = GetWorld()->GetFirstPlayerController()) {
        PC->bAutoManageActiveCameraTarget = false;
        PC->SetViewTarget(Camera);
    }
    Drive->LastTime = FPlatformTime::Seconds();
}

void AOTDriveMode::EndPlay(const EEndPlayReason::Type Reason) {
    if (Drive) Drive->World.Close();
    Drive.Reset();
    Super::EndPlay(Reason);
}

void AOTDriveMode::Tick(float DeltaSeconds) {
    Super::Tick(DeltaSeconds);
    if (!Drive) return;
    auto& D = *Drive;
    const double Now = FPlatformTime::Seconds();
    const double Elapsed = Now-D.LastTime;
    D.LastTime = Now;
    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Client = GetWorld()->GetGameViewport();
    if (!PC || !Client || !Client->Viewport) return;
    if (!Client->Viewport->HasFocus()) {
        if (D.HasFocus) PC->FlushPressedKeys();
        D.HasFocus = false;
        return;
    }
    D.HasFocus = true;
    auto Press = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
    auto Held = [PC](FKey K) { return PC->IsInputKeyDown(K); };
    if (Press(EKeys::Escape)) { FPlatformMisc::RequestExit(false); return; }
    if (Press(EKeys::B)) {
        D.Import();
        PC->FlushPressedKeys();
        D.LastTime = FPlatformTime::Seconds();
        return;
    }
    if (Press(EKeys::Tab)) D.Switch((D.Index+1)%8);
    if (!D.Run) return;
    if (!D.Run->state().currentSnapshot().detachBlackout && Press(EKeys::G)) D.Gallery = D.Gallery<0 ? 0 : -1;
    if (D.Gallery>=0) {
        if (Press(EKeys::Right)) D.Gallery = (D.Gallery+1)%3;
        if (Press(EKeys::Left)) D.Gallery = (D.Gallery+2)%3;
        float X=0, Y=0;
        PC->GetInputMouseDelta(X,Y);
        if (Held(EKeys::LeftMouseButton)) D.Angle += X*.012f;
        D.Radius = FMath::Clamp(D.Radius-140.f*PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis),1200.f,3400.f);
    } else if (Press(EKeys::F5) || Press(EKeys::F9) || Press(EKeys::F6)) {
        D.FileAction(Press(EKeys::F5),Press(EKeys::F6));
        D.LastTime = FPlatformTime::Seconds();
    } else {
        using namespace ot::sim;
        if (Press(EKeys::V)) D.View = (D.View+1)%3;
        if (Press(EKeys::R)) D.Run->retry();
        const auto& S = D.Run->state().currentSnapshot();
        if (Press(EKeys::A)) {
            if (S.mode == SignalMode::Normal) D.Run->signal(SignalMode::Atc,S.limitMps);
            else D.Run->signal(SignalMode::Normal,std::nullopt);
        }
        Command Input;
        Input.pauseToggle = Press(EKeys::P);
        Input.joinInput = Press(EKeys::SpaceBar);
        Input.retryJoin = Press(EKeys::R) && S.phase == RunPhase::Joining;
        Input.brake = Held(EKeys::S) || Held(EKeys::Down);
        Input.throttle = !Input.brake && (Held(EKeys::W) || Held(EKeys::Up));
        D.Run->advance(Elapsed,Input);
    }
    D.World.Update(Camera,D.Run->state(),D.Generation,D.View,D.Gallery,D.Angle,D.Radius);
}

void AOTDriveHUD::DrawHUD() {
    Super::DrawHUD();
    auto* Mode = GetWorld()->GetAuthGameMode<AOTDriveMode>();
    if (!Mode || !Mode->Drive || !Canvas) return;
    const auto& D = *Mode->Drive;
    const FLinearColor Paper(.93f,.97f,1), Blue(.18f,.67f,1), Gold(1,.71f,.19f), Ink(.008f,.021f,.045f,.91f);
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float Scale = FMath::Clamp(W/900.f,.7f,1.7f);
    auto Label = [&](const FString& T,float X,float Y,FLinearColor C,float Z=1.f) {
        DrawText(T,C,X*Scale,Y*Scale,nullptr,Z*Scale);
    };
    DrawRect(Ink,0,0,W,76*Scale);
    if (!D.Run) { Label(D.Status,18,17,Gold); return; }
    const auto& Sim = D.Run->state();
    const auto& S = Sim.currentSnapshot();
    if (S.detachBlackout) {
        DrawRect(FLinearColor::Black,0,0,W,H);
        if (S.phase==ot::sim::RunPhase::Paused) Label(TEXT("一時停止    P で再開"),18,17,Paper);
        return;
    }
    const auto Hud = ot::sim::buildHudDisplay(S,Sim.service(),Sim.resolvedPath(),Sim.nodeNames());
    const auto& End = Sim.service().calls.back().nodeId;
    const auto EndName = Sim.nodeNames().find(End);
    const auto Destination = U(EndName == Sim.nodeNames().end() ? End : EndName->second);
    const bool Legacy = Sim.service().era.find("legacy") != std::string::npos;
    const TCHAR* Views[] = {TEXT("運転席"),TEXT("車外"),TEXT("客室")};
    const TCHAR* Models[] = {TEXT("113系"),TEXT("E217系"),TEXT("E235系1000番台")};
    if (D.Gallery>=0) {
        Label(FString(TEXT("車両展示室   "))+Models[D.Gallery],18,8,Paper,1.6f);
        Label(TEXT("← →  車種    ドラッグ  回転    ホイール  拡縮    G  運転へ戻る"),18,45,Blue);
        return;
    }
    Label(FString::Printf(TEXT("%02d  %s 行   %d両   %s    %s"),D.Index+1,*Destination,int(S.carCount),
          Views[D.View],Legacy ? TEXT("非公式・架空運行（史料未照合）") : TEXT("非公式・架空運行")),16,8,Paper,1.25f);
    Label(TEXT("B 取込   Tab 便    V 視点    G 展示    A ATC    P 一時停止    F5 保存    F9 復帰    F6 再生    Esc 終了"),16,44,Blue);
    const float Y = H/Scale-106;
    DrawRect(Ink,0,Y*Scale,W,106*Scale);
    Label(FString::Printf(TEXT("%d km/h"),Hud.speedKmh),16,Y+10,Paper,2.f);
    Label(Hud.nextStationName ? FString::Printf(TEXT("次は %s    %.0f m"),*U(*Hud.nextStationName),*Hud.remainingM) :
          TEXT("終着駅"),210,Y+13,Paper,1.6f);
    auto Speed = [](std::optional<int32> V) { return V ? FString::FromInt(*V) : FString(TEXT("—")); };
    Label(TEXT("○ 制限  ")+Speed(Hud.limitKmh),540,Y+12,Paper,1.3f);
    if (Hud.showAtcBadge) Label(TEXT("◆ 指示  ")+Speed(Hud.commandKmh),688,Y+12,Blue,1.3f);
    if (Hud.showPreview) Label(FString::Printf(TEXT("予告  %d km/h    %.0f m"),*Hud.previewLimitKmh,*Hud.previewRemainingM),540,Y+49,Gold);
    Label(TEXT("W / ↑ 力行    S / ↓ 制動"),16,Y+51,Paper);
    Label(D.Run->finished() ? TEXT("再生終了") : D.Status,210,Y+51,Blue);
    DrawRect(Blue,0,H-14*Scale,W*Hud.legRatio,4*Scale);
    DrawRect(Gold,0,H-6*Scale,W*Hud.routeRatio,3*Scale);
    FString Prompt;
    using ot::sim::RunPhase;
    if (S.phase == RunPhase::Paused) Prompt = TEXT("一時停止    P で再開");
    else if (S.phase == RunPhase::Failed) Prompt = TEXT("停止位置超過    R で再試行");
    else if (S.phase == RunPhase::Completed) Prompt = TEXT("運転終了");
    else if (S.joinPrompt) Prompt = FString::Printf(TEXT("%s連結   Space   %d / %d   R で再試行"),
        S.joinPrompt->lastAttemptFailed ? TEXT("再挑戦   ") : TEXT(""),int(S.tick-S.joinPrompt->startTick),int(S.joinPrompt->targetTick));
    else if (S.activeDoorCut) Prompt = TEXT("先頭車 ドアカット");
    else if (S.phase == RunPhase::Stopped) Prompt = TEXT("停車完了");
    if (!Prompt.IsEmpty()) {
        DrawRect(Ink,12*Scale,92*Scale,450*Scale,45*Scale);
        Label(Prompt,22,101,Gold,1.4f);
    }
}
