#include "OTDriveMode.h"
#include "Misc/App.h"
#include "Drive/FrameTrace.h"
#include "Drive/RouteRestrictions.h"
#include "Drive/KosugiDistance.h"
#include "Drive/HdrOutput.h"
#include "Slate/SceneViewport.h"
#include "Widgets/SWindow.h"
#include "Drive/RouteSignals.h"
#include "Drive/GraphicsFile.h"
#include "Drive/DisplayProbe.h"
#include "Drive/FrameIntervals.h"
#include "Drive/Preparation.h"
#include "Drive/MenuBenchmark.h"
#include "ShaderPipelineCache.h"
#include "HAL/IConsoleManager.h"
#include "Drive/MasterController.h"
#include "Drive/UnoCoupling.h"
#include "Drive/NavPalette.h"
#include "Drive/EnglishText.h"
#include "Drive/LinkSound.h"
#include "Drive/FleetSound.h"
#include "Drive/LinkTake.h"
#include "Drive/OTWorld.h"
#include "Drive/HudLayout.h"
#include "Drive/RouteGuide.h"
#include "Drive/StationNames.h"
#include "Drive/AreaDiagram.h"
#include "Drive/AreaLabels.h"
#include "Drive/RegionalDiagram.h"
#include "Drive/CabNavigation.h"
#include "Drive/BranchMeets.h"
#include "Drive/PassingStock.h"
#include "Drive/NavFeatures.h"
#include "Drive/CabMapTexture.h"
#include "Drive/PassTiming.h"
#include "Drive/TravelRate.h"
#include "Drive/PointCall.h"
#include "Drive/LimitWatch.h"
#include "Drive/AtsConfirm.h"
#include "Drive/Disruption.h"
#include "Drive/IncidentPanel.h"
#include "Drive/RadioCaptions.h"
#include "Drive/IncidentSigns.h"
#include "Drive/TrackSide.h"
#include "Drive/DoorCycle.h"
#include "Drive/PadDevice.h"
#include "Drive/Transfers.h"
#include "Drive/DepartureBoard.h"
#include "Drive/Crowd.h"
#include "Drive/MenuPath.h"
#include "Drive/Showroom.h"
#include "Drive/PauseMenu.h"
#include "Drive/SotetsuMeets.h"
#include "Drive/Headboard.h"
#include "RenderUtils.h"
#include "Misc/PackageName.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "AudioDevice.h"
#include "Drive/PresentTracker.h"
#if PLATFORM_MAC
#include "Drive/QualityBar.h"
#include "Drive/MacRenderPolicy.h"
#include "HAL/PlatformApplicationMisc.h"
#include "GenericPlatform/GenericWindow.h"
#include "Widgets/SWindow.h"
#endif
#if OT_WITH_BVE
#include "Drive/SelectScenario.h"
#include "IOTBve.h"
#include "Modules/ModuleManager.h"
#endif
#include "Drive/RunSession.h"
#include "Drive/StationTravel.h"
#if PLATFORM_MAC
bool OTOpenUpdater();
#endif
#include "Drive/FilmTape.h"
#include "Drive/AutoDrive.h"
#include "Data/OTDataValidator.h"
#include "Data/OTDigest.h"
#include "Sim/OTHudModel.h"
#include "Camera/CameraActor.h"
#include "DynamicRHI.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "Fonts/FontMeasure.h"
#include "Rendering/SlateRenderer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "RHI.h"
#include "RenderCore.h"
#include "RenderingThread.h"
#include "UnrealClient.h"

#include <algorithm>
#include <cmath>

// The editor only imports and cooks: compile this unit without optimisation.
#if WITH_EDITOR && defined(__clang__)
#pragma clang optimize off
#endif
// One function of its own for every check. Together in Tick they cost the
// compiler minutes. A check that returns early ends the tick, as before.
#ifdef __clang__
#define OT_CHECK_BODY __attribute__((noinline,optnone))
#else
#define OT_CHECK_BODY
#endif

namespace {

FString U(const std::string& Text) { return UTF8_TO_TCHAR(Text.c_str()); }

std::string Bytes(const TArray<uint8>& Data) {
    return Data.Num() ? std::string(reinterpret_cast<const char*>(Data.GetData()), Data.Num()) : std::string();
}

FString JsonEscape(const FString& In) {
    FString Out;
    Out.Reserve(In.Len() + 8);
    for (TCHAR C : In) {
        if (C == TEXT('\\')) Out += TEXT("\\\\");
        else if (C == TEXT('"')) Out += TEXT("\\\"");
        else if (C == TEXT('\n')) Out += TEXT("\\n");
        else if (C == TEXT('\r')) Out += TEXT("\\r");
        else if (C == TEXT('\t')) Out += TEXT("\\t");
        else Out.AppendChar(C);
    }
    return Out;
}

ot::sim::Command ComputeAutopilot(const ot::sim::Simulation& Sim) {
    using namespace ot::sim;
    Command Cmd;
    const auto& Snap = Sim.currentSnapshot();
    if (Snap.phase == RunPhase::Ready || Snap.phase == RunPhase::Stopped) {
        Cmd.throttle = 0.8;
        return Cmd;
    }
    if (Snap.phase == RunPhase::Joining && Snap.joinPrompt) {
        const auto& Jp = *Snap.joinPrompt;
        const int64_t Elapsed = static_cast<int64_t>(Snap.tick - Jp.startTick);
        if (Elapsed + 1 == Jp.targetTick) {
            Cmd.joinInput = true;
        }
        return Cmd;
    }
    if (Snap.phase != RunPhase::Running) {
        return Cmd;
    }
    const auto& Calls = Sim.service().calls;
    const size_t NextIdx = Snap.callIndex + 1;
    if (NextIdx >= Calls.size()) return Cmd;
    const double TargetM = Sim.resolvedPath().cumulativeM[static_cast<size_t>(Calls[NextIdx].vertex)];
    const double RemM = TargetM - Snap.pathM;
    const double V = Snap.speedMps;
    double CruiseV = 20.0;
    if (Snap.limitMps) {
        CruiseV = std::clamp(*Snap.limitMps - 0.8, 18.0, 32.2);
    }
    const double Decel = 0.92;
    const double BrakeDist = (V * V) / (2.0 * Decel);
    if (RemM <= 1.2) {
        Cmd.brake = 1.0;
    } else if (RemM <= BrakeDist + 20.0) {
        const double DesiredDecel = (V * V) / (2.0 * std::max(0.5, RemM));
        Cmd.brake = std::clamp(DesiredDecel / 1.05, 0.15, 1.0);
    } else if (V < CruiseV) {
        Cmd.throttle = 0.90;
    } else if (V > CruiseV + 0.8) {
        Cmd.brake = 0.25;
    }
    return Cmd;
}

bool WriteRawCallbacks(const FString& Folder,const ot::present::CaptureStats& Stats) {
    if(Stats.callbacks.empty())return true;
    FString Data=TEXT("acquired,drawable_id,callback_ns,present_ns,path_m,disposition\n");
    Data.Reserve(int(Stats.callbacks.size()*78+100));
    for(const auto& V:Stats.callbacks)
        Data+=FString::Printf(TEXT("%llu,%llu,%llu,%llu,%.5f,%d\n"),
            static_cast<unsigned long long>(V.acquired),static_cast<unsigned long long>(V.drawable),
            static_cast<unsigned long long>(V.callbackNs),static_cast<unsigned long long>(V.presentNs),V.pathM,V.status);
    return FFileHelper::SaveStringToFile(Data,*FPaths::Combine(Folder,TEXT("callbacks.csv")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

struct FPresentSummary {
    uint64 Count = 0;
    double AvgFps = 0.0;
    double Low1PctFps = 0.0;
    double P95Ms = 0.0;
    double P99Ms = 0.0;
    double MaxMs = 0.0;
    int32 Over100Ms = 0;
};

FPresentSummary WritePresentsCsv(const FString& OutDir, const std::vector<ot::present::PresentSample>& Presents) {
    FPresentSummary S;
    S.Count = Presents.size();
    FString Csv = TEXT("present_id,present_ns,path_m,drawable_id,gt_ms,rt_ms,gpu_ms,hw_ts\n");
    for (const auto& P : Presents) {
        Csv += FString::Printf(TEXT("%llu,%llu,%.4f,%llu,%.3f,%.3f,%.3f,%d\n"),
            static_cast<unsigned long long>(P.presentId),
            static_cast<unsigned long long>(P.presentNs),
            P.pathM,
            static_cast<unsigned long long>(P.drawableId),
            P.gameThreadMs,
            P.renderThreadMs,
            P.gpuFrameMs,
            P.hasHardwareTimestamp ? 1 : 0);
    }
    FFileHelper::SaveStringToFile(Csv, *FPaths::Combine(OutDir, TEXT("presents.csv")));

    if (Presents.size() >= 2) {
        std::vector<uint64_t> Intervals;
        Intervals.reserve(Presents.size() - 1);
        uint64_t TotalNs = 0;
        for (size_t i = 1; i < Presents.size(); ++i) {
            const uint64_t Diff = Presents[i].presentNs - Presents[i - 1].presentNs;
            Intervals.push_back(Diff);
            TotalNs += Diff;
            if (Diff > 100000000ULL) ++S.Over100Ms;
        }
        std::sort(Intervals.begin(), Intervals.end());
        const size_t N = Intervals.size();
        const size_t Slow = std::max<size_t>(1, static_cast<size_t>(std::ceil(static_cast<double>(N) / 100.0)));
        uint64_t SlowSum = 0;
        for (size_t i = N - Slow; i < N; ++i) SlowSum += Intervals[i];
        if (TotalNs > 0) S.AvgFps = static_cast<double>(N) * 1e9 / static_cast<double>(TotalNs);
        if (SlowSum > 0) S.Low1PctFps = static_cast<double>(Slow) * 1e9 / static_cast<double>(SlowSum);
        const size_t I95 = std::min(N - 1, static_cast<size_t>(std::ceil(0.95 * static_cast<double>(N))) - 1);
        const size_t I99 = std::min(N - 1, static_cast<size_t>(std::ceil(0.99 * static_cast<double>(N))) - 1);
        S.P95Ms = static_cast<double>(Intervals[I95]) / 1e6;
        S.P99Ms = static_cast<double>(Intervals[I99]) / 1e6;
        S.MaxMs = static_cast<double>(Intervals.back()) / 1e6;
    }
    return S;
}

const TCHAR* BuildConfigName() {
#if UE_BUILD_SHIPPING
    return TEXT("Shipping");
#elif UE_BUILD_DEVELOPMENT
    return TEXT("Development");
#elif UE_BUILD_DEBUG
    return TEXT("Debug");
#else
    return TEXT("Unknown");
#endif
}

} // namespace


struct FOTDrive {
    std::unique_ptr<ot::game::RunSession> Run;
    FOTWorld World;
#if PLATFORM_MAC
    FOTQualityBar QualityBar;
    ot::mac::BackgroundCap Background;
    void WindowFocus(bool Active) {
        if(!GEngine || GIsEditor || !TestMode.IsEmpty())return;
        const float Current=GEngine->GetMaxFPS();
        const float Desired=Background.onFocus(Active,Current);
        if(Current!=Desired)GEngine->SetMaxFPS(Desired);
    }
#endif
    uint64 Generation = 0;
    ot::game::MasterController Handle;
    ot::game::UnoCoupling Link;
    bool YokokawaDone=false;
    double YokokawaSince=0.;
    std::unique_ptr<ot::game::RunSession> Yard;
    int StationTask()const{
        using Phase=ot::sim::RunPhase;
        if(!Run || Run->replaying() || Home.active() || SettingsOpen || PauseOpen || Gallery>=0 ||
           Departure.pending() || Travel.busy() || ShowHelp || MapRow>=0 || Benchmark.active() || Link.active())return -1;
        const auto& State=Run->state();
        const auto& S=State.currentSnapshot();
        if(S.phase!=Phase::Ready && S.phase!=Phase::Stopped && S.phase!=Phase::Running)return -1;
        // An express leaves stations out, so its nth call is not the nth stop of the
        // line. The tasks name the stop.
        const auto& Calls=State.service().calls;
        if(S.callIndex>=Calls.size())return -1;
        return ot::game::UnoCoupling::atStation(State.service().id,size_t(Calls[S.callIndex].vertex),S.pathM,S.speedMps);
    }
    bool OpenTask(int Slot,ACameraActor* Camera){
        const auto* Job=ot::game::expansion::atSlot(Slot);
        const int T=Job?ot::game::UnoCoupling::task(Job->id):-1;
        const bool FromPicker=Home.active() && Link.selecting() && T==ot::game::UnoCoupling::okayama;
        if(T<0 || (Link.active() && !FromPicker) || (!Home.active() && StationTask()!=T) ||
            !Switch(Slot,false,nullptr,false,false,false,true))return false;
        // Keep the previous exercise open on a failed load.
        if(FromPicker)Link.close();
        if(!Link.startTask(T)){Yard.reset();return false;}
        ReleaseControls();Rate.reset();World.Audio.StopSpeech();
        ++Generation;
        World.ApplyEnvironment(Link.atOkayama()?EOTTimeOfDay::Night:TimeOfDay,Home.active()?Home.forecast:Weather);
        ShowLink(Camera);LastTime=FPlatformTime::Seconds();
        return true;
    }
    void CloseTask(ACameraActor* Camera){
        Link.close();Yard.reset();ReleaseControls();++Generation;
        World.ApplyEnvironment(TimeOfDay,Weather);
        if(Home.active())DisplayTrain(Camera);
        else if(Run){
            World.TitleCamera=false;
            World.Update(Camera,Run->state(),Run->pack().get(),Generation,View,Gallery,Angle,Radius,0.f,0.f);
        }
        LastTime=FPlatformTime::Seconds();
    }
    void ShowLink(ACameraActor* Camera) {
        if (!Yard || !Link.active())return;
        const auto& A=Link.lever.selected;
        World.Update(Camera,Yard->state(),Yard->pack().get(),Generation,1,-1,0.f,0.f,
            float(A.power),float(A.brake),&Link);
    }
    bool HornMuted=false;
    int SoundRow=-1,SoundArea=0;
    ot::game::Showroom Show;
    int SoundAction=0;
    void ReleaseControls() {
        Handle.release();
        World.Audio.SetHorn(false);
    }
    ot::game::MasterController::Indication CurrentHandles() const {
        using ot::sim::RunPhase;
        const auto& S=Run->state().currentSnapshot();
        const auto& Applied=Run->controls();
        const bool Live=HasFocus && !S.detachBlackout && S.phase!=RunPhase::Failed &&
            S.phase!=RunPhase::Paused && S.phase!=RunPhase::Completed &&
            !(S.phase==RunPhase::Joining && Run->coupling().failed());
        return Handle.indication(Live,Run->automatic() || Run->replaying(),Applied.throttle,Applied.brake);
    }
    int Index = 0, View = 0, Gallery = -1;
    float Angle = -.75f, Radius = 1730;
    FString Status;
    double ArrivalNoticeUntil=0.;
    double LastTime = 0;
    bool HasFocus = true;
    float LastThrottle = 0.f;
    float LastBrake = 0.f;
    bool ShowTelemetry = false;
    double LastGtMs = 0.0;
    double LastRtMs = 0.0;
    double LastGpuMs = 0.0;
    EOTTimeOfDay TimeOfDay = EOTTimeOfDay::Day;
    EOTWeather Weather = EOTWeather::Clear;
    FOTGraphicsSettings Graphics = FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
    FOTGraphicsSettings DraftGraphics = FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
    ot::game::HudPreference HudPref;
    ot::game::RouteGuide Guide;
    ot::game::PassTiming Timing;
    mutable FOTCabMap CabMap;
    int MapStyle=0,DraftMapStyle=0;
    ot::nav::Theme NavTheme,DraftNavTheme;
    int NavEnglish=0,DraftNavEnglish=0;
    int HdrOutput=0,DraftHdr=0;
    ot::nav::Picker::Part PickerDrag=ot::nav::Picker::None;
    ot::settings::DisplayWatch Display;
    ot::settings::InnerScale InnerSize;
    int HoldOnDisplay=1,DraftHold=1;
    FString PauseNote,ProbeSets;
    FIntPoint WantedOutput=FIntPoint::ZeroValue;   // zero: the window decides
    double OutputAt=0.;
    int OutputTries=0;
    bool OutputSized=false,Adapting=false;
    void SetHeld() {
        if(!Run || Home.active() || Link.active() || PauseOpen || Benchmark.active() || Departure.pending() || Travel.busy())return;
        PauseOpen=true;PauseRow=0;HudPref.open();ShowHelp=false;TimetablePage=-1;MapRow=-1;
        if(!Run->replaying() && Run->state().currentSnapshot().phase!=ot::sim::RunPhase::Paused) {
            ot::sim::Command Command;Command.pauseToggle=true;
            Run->advance(0,Command);
        }
        PauseNote=TEXT("画面が変わったため、一時停止しました");
    }
    int DistanceUnit=0,DraftDistanceUnit=0;
    int AnnouncementMode=0,DraftAnnouncementMode=0;
    int ReadLimit=1,DraftReadLimit=1; // speed limits read aloud
    int Pointing=1,DraftPointing=1; // the driver points and calls
    int RadioTalk=1,DraftRadio=1;     // incident talk with voices
    ot::game::LimitCall LimitVoice;
    ot::game::PointCall PointVoice;
    ot::game::WaitSkip Skip;
    int WheelMode=0,DraftWheel=0;
    int IncidentRate=1,DraftIncidents=1;
    ot::game::Disruption Incidents;
    ot::incident::Captions Talk;
    mutable FOTIncidentSigns Signs;
    void ListenIn(){
        const auto& Now=Run->state().currentSnapshot();
        const auto& Calls=Run->state().service().calls;
        const auto& Names=Run->state().nodeNames();
        const auto Next=Now.callIndex+1<Calls.size()?Names.find(Calls[Now.callIndex+1].nodeId):Names.end();
        const auto* Row=Next==Names.end()?nullptr:ot::audio::station(Next->first);
        Talk.update(uint64_t(Generation),Incidents,Now.tick,Row?std::string(Row->key):std::string(),Next==Names.end()?std::string():Next->second);
    }
    // The weather is picked by the game. One section driven, by hand or by the
    // automatic drive, lets the player choose any weather from then on.
    ot::weather::Section SkyRun;
    FString SkyNote;
    double SkyNoteUntil=0.;
    FString SkyPath()const{return FPaths::Combine(TestMode.IsEmpty()?FPaths::ProjectSavedDir():TestOutDir,TEXT("OTWeather.txt"));}
    EOTWeather DrawSky()const{
        const uint64 Mixed=(FPlatformTime::Cycles64()^0x5bd1e995ull)*0x9E3779B97F4A7C15ull;
        return ot::weather::draw(double(Mixed>>11)/9007199254740992.);
    }
    void LoadSky(){
        ot::weather::License Known;FString Body;
        if(FFileHelper::LoadFileToString(Body,*SkyPath()))Known.load(TCHAR_TO_UTF8(*Body));
        Home.license=Known;
        Home.guide(Known,DrawSky());
    }
    void SayAboutSky(const FString& Words){SkyNote=Words;SkyNoteUntil=FPlatformTime::Seconds()+7.;}
    void SkyWatch(){
        if(!Home.guided || Run->replaying())return;
        const auto& Drive=Run->state();
        if(!SkyRun.update(uint64_t(Generation),Drive.currentSnapshot().tick,Drive.stopRecords().size(),Weather) ||
           !Home.license.unlock())return;
        FFileHelper::SaveStringToFile(U(Home.license.encode()),*SkyPath(),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        SayAboutSky(TEXT("1区間クリア　すべての天気を選べるようになりました"));
    }
    ot::game::Disruption::Sky SkyNow()const{
        const auto& Now=ot::weather::get(Weather);
        return {Now.wind>.6f,!Now.snow && Now.rainGain>.2f,Weather==EOTWeather::Thunderstorm || Weather==EOTWeather::Typhoon};
    }
    void ArmIncidents(){
        // Recorded tests keep an undisturbed line.
        const bool Wanted=TestMode.IsEmpty() || TestMode==TEXT("incident");
        Incidents.reset(Run->state(),ot::game::Disruption::variation(Run->state().currentSnapshot().runId),
            Wanted?ot::game::Disruption::Rate(IncidentRate):ot::game::Disruption::Rate::Off,
            SkyNow());
    }
    // The agreed change of train: the same platform, but a set of the other
    // company that may run on to the station beyond.
    double ChangeSince=0.;
    void ContinueBeyond(){
        using namespace ot::game;
        using R=expansion::Route;
        const auto* From=expansion::working(Run->state().service().id);
        if(!From)return;
        const R To=From->route==R::EbinaKawagoe?R::EbinaOgawa:R::ShonanOgawa;
        int Slot=-1;
        for(int I=expansion::First;I<=expansion::Last && Slot<0;++I)if(expansion::atSlot(I)->route==To)Slot=I;
        if(Slot<0 || !Switch(Slot))return;
        const auto CallOf=[this](const char* Id){
            const auto& Calls=Run->state().service().calls;
            for(size_t I=0;I<Calls.size();++I)if(Calls[I].nodeId==Id)return int(I);
            return -1;
        };
        StationTravel Ride;
        if(Ride.start(*Run,CallOf(Disruption::Fork))){
            auto Now=StationTravel::Step::Busy;
            while(Now==StationTravel::Step::Busy)Now=Ride.step(20000);
            if(Now==StationTravel::Step::Arrived)if(auto Next=Ride.take()){
                Run=std::move(Next);
                Run->curtail(CallOf(Disruption::Beyond));
            }
        }
        Rate.reset();
        Timing.build(Guide,Run->state().resolvedPath(),Run->state().service());
        ++Generation;TransferTime={};LastThrottle=LastBrake=0;
        Status=TEXT("東急線直通に乗り換えました");
    }
    void OpenPreferences(){
        DraftWheel=WheelMode;
        DraftIncidents=IncidentRate;
        DraftMapStyle=MapStyle;
        DraftNavEnglish=NavEnglish;DraftHdr=HdrOutput;DraftHold=HoldOnDisplay;
        DraftNavTheme=NavTheme;PickerDrag=ot::nav::Picker::None;
        DraftDistanceUnit=DistanceUnit;
        DraftAnnouncementMode=AnnouncementMode;DraftReadLimit=ReadLimit;DraftRadio=RadioTalk;DraftPointing=Pointing;
    }
    bool ShowNavigation=true,NavigationAtStationsOnly=false;
    ot::game::TravelRate Rate;
    ot::game::DepartureClock Departure;
    ot::game::DepartureBoard Home;
    bool DeparturesLoaded=false;
    FKey ScriptKey;
    bool ReadDepartures() {
        if (DeparturesLoaded)return true;
        for (const bool Branch:{false,true}) {
            const auto FileName=Branch?TEXT("Data/Slice/kurihama_zushi_slice.json"):TEXT("Data/Routes/yokosuka_local.json");
            TArray<uint8> Data;
            ot::data::ScenarioBundle Bundle;
            std::vector<ot::data::Diagnostic> Errors;
            if (!FFileHelper::LoadFileToArray(Data,*FPaths::Combine(FPaths::ProjectDir(),FileName)) ||
                !ot::data::loadScenarioBundleFromJson(Bytes(Data),Bundle,Errors) ||
                (!Branch && (!ot::game::appendTokyo(Bundle) || !ot::game::appendChiba(Bundle) || !ot::game::appendDown(Bundle) || !ot::game::sotetsu::append(Bundle) || !ot::game::hapi::append(Bundle) || !ot::game::tokyu::append(Bundle) || !ot::game::expansion::append(Bundle) || !ot::game::extendKosugi(Bundle) || !ot::game::expansion::appendTrials(Bundle))) || !ot::data::validateScenarioBundle(Bundle).ok)return false;
            // The menu shows the same working times as the run itself.
            for(auto& Trip:Bundle.services)if(!ot::game::applyRestrictions(Bundle,Trip))return false;
            if(!Home.read(Bundle,Branch))return false;
        }
        DeparturesLoaded=true;
        return true;
    }
    bool BeginSelectedTrip() {
        if(!DeparturesLoaded || !Home.routes() || false)return false;
        const auto Before=Weather;
        Weather=Home.forecast; // the plan of incidents looks at it
        if(!Switch(Home.current().slot)){Weather=Before;return false;}
        if(Home.guided)Home.drawn=DrawSky(); // for the next train
        YokokawaDone=false;YokokawaSince=0.;
        return true;
    }
    void OpenTitle(bool CanResume) {
        Rate.reset();
        Home.home(CanResume && Run && Run->state().currentSnapshot().phase!=ot::sim::RunPhase::Completed);
        if (!ReadDepartures())Status=TEXT("運転データを読み込めません");
        else Status.Empty();
        SettingsOpen=PauseOpen=ShowHelp=ShowTelemetry=HideHud=false;
        TimetablePage=-1;MapRow=-1;Travel.cancel();
        World.Traffic.Inspect=-1;
        World.TitleCamera=true;
    }
    // The class chosen in the vehicle hall, seen from where the player put
    // the camera. The running trip is neither changed nor advanced.
    void DisplayShow(ACameraActor* Camera) {
        const int Item=Show.item();
        const auto* Trip=!Show.passing && Item>=0?&Home.services[Item]:nullptr;
        World.TitleCamera=false;World.ShowShift=.19f;
        World.Traffic.Inspect=Show.passing?Item:-1;
        World.GalleryElevation=Show.height;
        World.Fleet.PreviewStock=Trip && Trip->series>=3?Trip->series-3:-1;
        World.Fleet.PreviewSlot=World.Fleet.PreviewStock>=0?Trip->slot:-1;
        const int Series=Trip?std::min(2,Trip->series):0;
        const bool Whole=Trip && Show.body==0;
        World.Fleet.PreviewTrain=Whole?Item:-1;
        World.Fleet.PreviewCars=Whole?&Trip->stock:nullptr;
        World.ShowCar=Show.body==0?Show.car:0;
        const int Count=Show.cars(Home);
        // The last cab faces the other way: its front view is taken from there.
        const bool Tail=Show.body==0 && Count>1 && Show.car+1==Count;
        World.Update(Camera,Run->state(),Run->pack().get(),Generation,1,ot::game::Showroom::groups[Show.body]*3+Series,
            Show.angle+(Tail?PI:0.f),Show.radius);
        World.Fleet.PreviewTrain=-1;World.Fleet.PreviewCars=nullptr;World.ShowCar=0;
        World.Fleet.PreviewStock=World.Fleet.PreviewSlot=-1;
        if(Trip)World.Fleet.SetHeadboard(ot::game::headboardPage(std::string_view(Trip->node),false));
    }
    void DisplayTrain(ACameraActor* Camera) {
        if(!Run)return;
        if(Home.showroom()){DisplayShow(Camera);return;}
        World.ShowShift=0.f;World.GalleryElevation=320.f;World.Traffic.Inspect=-1;
        // Preview the Uno service on the cover without changing the selected
        // row or the live train. The highlighted train takes precedence.
        const auto* CoverTrip=DeparturesLoaded && Home.expanded()?
            &Home.services[Home.rowFor(ot::game::expansion::UnoSlot+2)]:nullptr;
        const auto* PreviewTrip=Home.routes() && DeparturesLoaded?&Home.current():CoverTrip;
        World.Fleet.PreviewStock=PreviewTrip && PreviewTrip->series>=3?PreviewTrip->series-3:-1;
        World.Fleet.PreviewSlot=World.Fleet.PreviewStock>=0?PreviewTrip->slot:-1;
        const int Preview=PreviewTrip?std::min(2,PreviewTrip->series):2;
        World.TitleCamera=true;World.TitleShift=Home.routes()?296.f:0.f;
        World.PreviewPractice=Home.routes() && PreviewTrip && ot::game::UnoCoupling::task(PreviewTrip->serviceId)>=0;
        World.Update(Camera,Run->state(),Run->pack().get(),Generation,1,Preview,.58f,2140.f);
        World.Fleet.PreviewStock=-1;
        World.Fleet.PreviewSlot=-1;
        // Keep the studio gallery itself on page zero. The departure preview
        // follows the timetable even when two choices use the same model.
        const bool Selected=Home.routes() && DeparturesLoaded;
        World.Fleet.SetHeadboard(ot::game::headboardPage(
            Selected?std::string_view(Home.current().node):
            (TestMode.IsEmpty() || TestMode==TEXT("startup"))?std::string_view("chiba"):std::string_view("ofuna"),false));
    }
    ot::game::TransferClock TransferTime;
    bool SettingsOpen=false, PauseOpen=false, ShowHelp=false, HideHud=false;
    int32 PauseRow=0, TimetablePage=-1;
    int MapRow=-1;
    bool MapConfirm=false,MapError=false;
    ot::game::StationTravel Travel;
    FOTFilmTape Film;
    FOTFrameTrace Frames;
    FOTDisplayProbe Monitor;
    FOTMenuBenchmark Benchmark;
    std::string BeforeBench,BenchSettings;
    FIntPoint BenchOuter=FIntPoint::ZeroValue;
    FString BenchFailed;
    ot::startup::Preparation Startup;
    FRenderCommandFence PrepFence;
    bool CacheEnabled=false,PrepLogged=false;
    FIntPoint OutputPx=FIntPoint::ZeroValue;
    double Fps=0, LowFps=0, FrameMs=0, LoadMs=0,P95Ms=0;
    FString ResourceText=TEXT("CPU —    GPU —");
    TArray<float> FrameTimes;
    int32 FrameIndex=0;
    double ResourceTime=0;
    static FIntPoint Pixels(int Index) {
        const auto& Dims=OTResolutions[FMath::Clamp(Index,0,4)];
        return FIntPoint(Dims[0],Dims[1]);
    }
    static FString ResolutionName(int Index) {
        const auto R=Pixels(Index);
        return FString::Printf(TEXT("%d × %d"),R.X,R.Y);
    }
    // Real play, and the test that switches between window and full screen.
    bool LiveScreen()const{return TestMode.IsEmpty() || TestMode==TEXT("screens");}
    // The drawable gets the chosen pixels whatever size the window has.
    void WantOutput(FIntPoint Size) {WantedOutput=Size;OutputAt=FPlatformTime::Seconds()+.3;WatchOutputUntil=OutputAt+4.;OutputTries=0;}
    double WatchOutputUntil=0.;
    FIntPoint DrawnPx=FIntPoint::ZeroValue; // the layer on the display, as last seen
    bool PlainSwitch=false; // the switch as it was, for the comparison test only
    void KeepOutput(UGameViewportClient* Client,double Now) {
        if(WantedOutput.X<1 || Benchmark.active() || Now<OutputAt || !Client || OutputTries>=20)return;
        auto* Scene=Client->GetGameViewport();
        const auto Pane=Client->GetWindow();
        if(!Scene || !Pane)return;
        // The end of a switch reports the window once more, and the back
        // buffer takes that size while the scene keeps the chosen one. Full
        // screen reads the size asked for here, so say it before resizing.
        const bool Drawn=DrawnPx.X<1 || DrawnPx==WantedOutput || PlainSwitch;
        if(Scene->GetSizeXY()==WantedOutput && Drawn){OutputTries=0;return;}
        ++OutputTries;OutputAt=Now+(Now<WatchOutputUntil && !PlainSwitch?.25:.5);
        if(!PlainSwitch && FSlateApplication::IsInitialized())
            FSlateApplication::Get().GetRenderer()->RequestResize(Pane,WantedOutput.X,WantedOutput.Y);
        Scene->SetViewportSize(WantedOutput.X,WantedOutput.Y);
    }
    void FollowWindow(UGameViewportClient* Client) {
        WantedOutput=FIntPoint::ZeroValue;
        if(Client)if(const auto Pane=Client->GetWindow())Pane->SetIndependentViewportSize(FVector2D::ZeroVector);
    }
    // Cursor in output pixels. The picture is centred in the window.
    static bool Pointer(UGameViewportClient* Client,float& X,float& Y) {
        const auto Pane=Client?Client->GetWindow():nullptr;
        if(!Pane || !Client->Viewport || !FSlateApplication::IsInitialized())return false;
        const auto Rect=Pane->GetClientRectInScreen();
        const FVector2D Size=Rect.GetSize(),Out=FVector2D(Client->Viewport->GetSizeXY());
        if(Size.X<=0 || Size.Y<=0 || Out.X<=0 || Out.Y<=0)return false;
        const float K=FMath::Min(Size.X/Out.X,Size.Y/Out.Y);
        const FVector2D At=FSlateApplication::Get().GetCursorPos()-Rect.GetTopLeft()-(Size-Out*K)*.5f;
        X=At.X/K;Y=At.Y/K;
        return X>=0 && Y>=0 && X<Out.X && Y<Out.Y;
    }
    void SetInner(int Percent) {
        if(auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))C->Set(float(Percent),ECVF_SetByCode);
        if(auto* C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.TemporalAA.Upsampling")))
            C->Set(Percent<100 && Graphics.AntiAliasing==2?1:0,ECVF_SetByCode);
    }
    void ApplyResolution() {
        if (!GEngine || GIsEditor) return;
        if (!LiveScreen()) {
            if (TestMode==TEXT("touchbar") || TestMode==TEXT("menubench")) {
                const auto Size=Pixels(Graphics.Resolution);
                UGameUserSettings::RequestResolutionChange(Size.X,Size.Y,EWindowMode::Windowed,false);
            }
            return;
        }
        auto* Settings=GEngine->GetGameUserSettings();
        if (Settings) {
            const auto& Screen=Display.current();
            const auto Points=ot::settings::windowPoints(Graphics.Resolution,Screen.roomW,Screen.roomH);
            Settings->SetScreenResolution(Graphics.FullScreen && Screen.known()?FIntPoint(Screen.width,Screen.height):FIntPoint(Points.x,Points.y));
            Settings->SetFullscreenMode(Graphics.FullScreen?EWindowMode::WindowedFullscreen:EWindowMode::Windowed);
            Settings->ApplyResolutionSettings(false);
            const auto Out=ot::settings::outputPixels(Graphics.Resolution,Graphics.FullScreen,Screen.width,Screen.height);
            WantOutput({Out.x,Out.y});
        }
    }
    void ApplyMode(EOTQualityPreset Preset) {
        const int OldResolution=Graphics.Resolution;
        Graphics=FOTGraphicsSettings::FromPreset(Preset);
        World.ApplyQuality(Graphics);
        if (OldResolution!=Graphics.Resolution) ApplyResolution();
        if (!SaveGraphicsSettings()) Status=TEXT("設定の保存に失敗しました");
    }

    ot::game::FrameIntervals Intervals;
    int32 TitleSeconds=0;
    double TitleStart=-1.;
    FString IntervalRows;
    const FString SessionStart=FDateTime::UtcNow().ToIso8601();
    void SaveIntervals(double Now,bool Finish=false){
        if((!TestMode.IsEmpty() && !TitleSeconds) || GIsEditor)return;
        if(TitleSeconds && TitleStart<0.)return;
        const auto Collect=[this](const ot::game::IntervalRow& Row){
            static const TCHAR* Labels[]={TEXT("transition"),TEXT("title"),TEXT("timetable"),
                TEXT("showroom"),TEXT("pause"),TEXT("drive"),TEXT("background"),TEXT("preparation")};
            IntervalRows+=FString::Printf(TEXT("%s,%s,%d,%d,%.6f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d\n"),
                *SessionStart,
                Labels[Row.screen+1],Row.slot,Row.count,Row.seconds,Row.fps,Row.lowFps,
                Row.medianMs,Row.p95Ms,Row.maxMs,Row.over50,Row.over100);
        };
        if(Finish)Intervals.flush(Collect);
        else {
            const int Page=Startup.active()?6:FSlateApplication::IsInitialized() && !FSlateApplication::Get().IsActive()?5:PauseOpen || SettingsOpen?3:Home.routes()?1:Home.showroom()?2:Home.active()?0:4;
            Intervals.sample(Now,Page,Page==4?Index:-1,Collect);
        }
        if(IntervalRows.IsEmpty() || (!Finish && IntervalRows.Len()<4096))return;
        const FString Folder=FPaths::Combine(GuardPlay || TitleSeconds?TestOutDir:FPaths::ProjectSavedDir(),TEXT("Performance"));
        const FString File=FPaths::Combine(Folder,TEXT("GameThread.csv"));
        auto& Files=IFileManager::Get();
        Files.MakeDirectory(*Folder,true);
        const int64 Size=Files.FileSize(*File);
        const bool Fresh=Size<=0 || Size>=4*1024*1024;
        FString Buffer=Fresh?TEXT("session_utc,screen,slot,n,seconds,mean_fps,slowest_1pct_fps,median_ms,p95_ms,max_ms,over50,over100\n"):TEXT("");
        Buffer+=IntervalRows;
        if(FFileHelper::SaveStringToFile(Buffer,*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &Files,Fresh?0:FILEWRITE_Append) || IntervalRows.Len()>65536)IntervalRows.Empty();
    }
    void SamplePerf(double Dt,double Now) {
        if (Dt<=0) return;
        FrameMs=Dt*1e3;
        if (FrameTimes.Num()<300) FrameTimes.Add(float(FrameMs));
        else FrameTimes[FrameIndex%300]=float(FrameMs);
        ++FrameIndex;
        if (Now<ResourceTime+.5) return;
        ResourceTime=Now;
        auto Values=FrameTimes;Values.Sort();
        double Total=0,Bottom=0;
        const int Count=FMath::DivideAndRoundUp(Values.Num(),100);
        for (int i=0;i<Values.Num();++i) {
            Total+=Values[i];
            if (i>=Values.Num()-Count) Bottom+=Values[i];
        }
        Fps=Values.Num()*1000./Total;
        LowFps=Count*1000./Bottom;
        P95Ms=Values[FMath::DivideAndRoundUp(Values.Num()*95,100)-1];
        FString Read;
        if (!TestOutDir.IsEmpty() && FFileHelper::LoadFileToString(Read,*FPaths::Combine(TestOutDir,TEXT("resources.txt"))))
            ResourceText=Read.Left(56);
        else ResourceText=FString::Printf(TEXT("CPU %.1f%%    GPU —"),FPlatformTime::GetCPUTime().CPUTimePct);
    }
    int32 SettingsRow = 0;
    bool TimetableDirect=false; // F1 while driving, not from the menu
    int32 HelpPage=0; // keyboard, controller
    int32 HelpPad=-1; // family drawn in the picture test
    bool GraphicsSaveRestoreOk = false;
    int32 LastDrawCalls = 0;
    int32 LastPrimitives = 0;
    uint64 PeakPhysicalBytes = 0, CurrentPhysicalBytes = 0;
    double MemorySampleSec=0.;

    void RecordFrame(double Seconds,double M) {
        const auto Inner=Monitor.Inner();
        Frames.Add({Seconds,M,float(FrameMs),float(LastGtMs),float(LastRtMs),float(LastGpuMs),
            float(CurrentPhysicalBytes/1048576.),float(World.LastTileSwapMs()),LastDrawCalls,LastPrimitives,
            World.ActiveCell(),World.TileSwapCount(),World.Nearby().family,
            Inner.X,Inner.Y,OutputPx.X,OutputPx.Y,Monitor.Thermal,
            float(World.PlacementMs),float(World.SubmissionMs),float(World.AsyncReadyMs),float(Monitor.ConsumeGC()),
            World.RegistrationCount,World.AssetWaits,Monitor.GCCount});
    }

    FString GraphicsPath() const {
        return FPaths::Combine(TestMode.IsEmpty() ? FPaths::ProjectSavedDir() : TestOutDir, TEXT("OTGraphicsSettings.txt"));
    }

    bool WriteSettings(const FOTGraphicsSettings& Candidate,int Hud) const {
        const ot::settings::Record Record{Candidate,Hud,ot::settings::CurrentVersion,MapStyle,DistanceUnit,AnnouncementMode,WheelMode,IncidentRate,NavTheme,NavEnglish,HdrOutput,HoldOnDisplay,ReadLimit,RadioTalk,Pointing};
        const auto Path=GraphicsPath(),Temp=Path+TEXT(".pending");
        if(!FFileHelper::SaveStringToFile(U(Record.encode()),*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
            return false;
        if(IFileManager::Get().Move(*Path,*Temp,true))return true;
        IFileManager::Get().Delete(*Temp,false);
        return false;
    }
    bool SaveGraphicsSettings() const {return WriteSettings(Graphics,int(HudPref.active));}

    bool LoadGraphicsSettings() {
        FString Body;
        const auto Path=GraphicsPath();
        if(!FFileHelper::LoadFileToString(Body,*Path))return false;
        ot::settings::Record Record;
        if(!Record.load(TCHAR_TO_UTF8(*Body)))return false;
        Graphics=Record.graphics;
        HudPref.load(Record.hud);MapStyle=Record.mapStyle;
        DistanceUnit=Record.distanceUnit;AnnouncementMode=Record.announcementMode;WheelMode=Record.wheelMode;IncidentRate=Record.incidents;NavTheme=Record.navTheme;NavEnglish=Record.english;HoldOnDisplay=Record.hold;ReadLimit=Record.readLimit;RadioTalk=Record.radio;Pointing=Record.point;OpenPreferences();
        if(Record.version<ot::settings::CurrentVersion) {
            auto Backup=Path+FString::Printf(TEXT(".v%d.bak"),Record.version);
            auto& Files=IFileManager::Get();
            if((!Files.FileExists(*Backup) && Files.Copy(*Backup,*Path,false)!=COPY_OK) || !SaveGraphicsSettings())
                Status=TEXT("以前の設定を読み込みました。移行結果は保存できませんでした");
        }
        return true;
    }

    // Isolated automated verification harness (disabled unless -OTDriveTest= is passed)
    FString TestMode;
    FString TestOutDir;
    // Opt-in liveness marker for manual testing with an isolated profile.
    // Keep TestMode empty: no synthetic input, frame cap or test session.
    bool GuardPlay = false;
    bool MenuButtonDown = false;
    int32 MenuClicks = 0;
    TArray<TWeakObjectPtr<UObject>> MenuGCProbe;
    FString BveTestDir;
    bool TestCaptureArmed = false;
    bool TestFinished = false;
    double NextFrameMarker=0.;
    int ChooserMoves=0; // key edges before departure, separate from the frame marker
    int CheckHold=0;double CheckHoldFrom=0.; // frames a check spent waiting
    void MarkFrame(double Now,bool Finishing=false) {
        if (!Run || (TestMode.IsEmpty() && !GuardPlay) || (!Finishing && Now<NextFrameMarker))return;
        NextFrameMarker=Now+.25;
        const auto* Active=Benchmark.driving() && Benchmark.course.session()?Benchmark.course.session():Run.get();
        const auto& S=Active->state().currentSnapshot();
        const auto Path=FPaths::Combine(TestOutDir,TEXT("drive_frame.json"));
        auto Data=FString::Printf(TEXT("{\"frame\":%d,\"station\":%d,\"tick\":%llu,\"m\":%.3f,\"gpu_ms\":%.4f,\"thermal\":%d,\"presented\":%llu,\"finishing\":%d}"),
            TestTicks,int(S.callIndex),static_cast<unsigned long long>(S.tick),S.pathM,LastGpuMs,
            ot::present::ThermalState(),static_cast<unsigned long long>(ot::present::PresentedCount()),int(Finishing));
        if(GuardPlay) {
            Data.LeftChopInline(1);
            Data+=FString::Printf(
                TEXT(",\"watch\":1,\"ready\":%d,\"home\":%d,\"list\":%d,\"slot\":%d,\"sky\":%d,\"automatic\":%d,\"paused\":%d,\"focused\":%d,\"cap\":%.1f,\"width\":%d,\"height\":%d,\"audioChannels\":%d,\"menuClicks\":%d,\"timetable\":%d}"),
                int(PrepLogged && !Startup.interrupted),int(Home.active()),int(Home.routes()),Index,
                int(Weather),int(Run->automatic()),int(PauseOpen),int(HasFocus),
                GEngine?GEngine->GetMaxFPS():0.f,OutputPx.X,OutputPx.Y,World.Audio.Playing(),MenuClicks,TimetablePage);
        }
        FFileHelper::SaveStringToFile(Data,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    }
    int32 TestTicks = 0;
    double TestStartSec = 0.0;
    double MixBeginSec = 0.;
    int32 MixElapsedTicks = 0;
    double WarmupSec = 60.0;
    bool WarmupDone = false;
    double WarmupPeakGtMs = 0.0;
    double WarmupPeakRtMs = 0.0;
    double WarmupPeakGpuMs = 0.0;
    double MaxPathRecorded = 0.0;
    TArray<FString> ServiceLogJson;
    TArray<FString> EventLogJson;
    TArray<FString> BveLogJson;
    bool SaveOk = false;
    bool LoadOk = false;
    bool ReplayOk = false;
    bool AtcOk = false;
    bool PauseOk = false;
    bool DoorCutObserved = false;
    bool DoorCutCleared = false;
    bool JoinPromptObserved = false;
    bool JoinSucceeded = false;
    size_t LastLoggedCallIndex = 0;
    int32 LastStationShot = -1;
    int32 CheckIndex=0,SettleFrames=0,PassIndex=0;
    int TaskFrame=0;
    uint64 TaskBaseTick=0;
    TSet<int32> ProbePasses; // individual indices in expansion::Traffic
    int32 FilmFrame=0,FilmView=0;
    uint64 FilmNext=0;
    int32 FujiPhotos=0;
    int32 FujiSettle=0;
    TArray<int32> ProbeStops; // ordered photo points for a single test session
    uint64 NextPageTick=0;
    bool AutoViolation=false;
    bool CurrentLimits=false;
    bool LimitBrake=false;

    // Declared before the device, whose audio callback reads it.
    ot::pad::Bank PadClips;
    std::unique_ptr<ot::pad::Device> Pad;
    ot::pad::Reading PadNow,PadWas;
    ot::pad::BrakeAim PadAim;
    ot::pad::NotchKeys PadNotch;
    double PadAccel=0;
    bool PadRunning=false;
    void OpenPad() {
        TArray<uint8> File;
        if(!TestMode.IsEmpty() && TestMode!=TEXT("pad"))return;
        // Without the bank the controller still drives and brakes by touch.
        if(!FFileHelper::LoadFileToArray(File,*FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Haptics/PadBank.bin"))) ||
           !PadClips.read(File.GetData(),size_t(File.Num())))
            UE_LOG(LogTemp,Warning,TEXT("Controller sound bank unavailable"));
        Pad.reset(new ot::pad::Device(PadClips));
    }
    static int PadKey(const FKey& K) {
        using ot::pad::Key;
        // Confirm and Cancel follow the letters on a Nintendo pad.
        struct FRow { FKey Name; Key Place; };
        const FRow Map[]={
            {EKeys::Gamepad_FaceButton_Bottom,Key::Confirm},{EKeys::Gamepad_FaceButton_Right,Key::Cancel},
            {EKeys::Gamepad_FaceButton_Left,Key::West},{EKeys::Gamepad_FaceButton_Top,Key::North},
            {EKeys::Gamepad_DPad_Up,Key::Up},{EKeys::Gamepad_DPad_Down,Key::Down},
            {EKeys::Gamepad_DPad_Left,Key::Left},{EKeys::Gamepad_DPad_Right,Key::Right},
            {EKeys::Gamepad_LeftShoulder,Key::L1},{EKeys::Gamepad_RightShoulder,Key::R1},
            {EKeys::Gamepad_LeftThumbstick,Key::L3},{EKeys::Gamepad_RightThumbstick,Key::R3},
            {EKeys::Gamepad_Special_Right,Key::Menu},{EKeys::Gamepad_Special_Left,Key::Options}};
        for(const auto& Row:Map)if(Row.Name==K)return int(Row.Place);
        return -1;
    }
    float PadAxis(const FKey& K) const {
        if(K==EKeys::Gamepad_LeftTriggerAxis)return PadNow.digitalTriggers?0.f:PadNow.l2;
        if(K==EKeys::Gamepad_RightTriggerAxis)return PadNow.digitalTriggers?0.f:PadNow.r2;
        if(K==EKeys::Gamepad_RightX)return PadNow.rightX;
        return K==EKeys::Gamepad_RightY?PadNow.rightY:0.f;
    }
    void PollPad(float Dt) {
        if(!Pad)return;
        using ot::sim::RunPhase;
        PadWas=PadNow;
        PadNow=Pad->poll();
        // A button already held when the pad appears is not a new press.
        if(!PadWas.connected)PadWas=PadNow;
        ot::pad::Feel F;
        const bool Menus=PauseOpen || SettingsOpen || Gallery>=0 || ShowHelp || Benchmark.active();
        if(Link.active()) {
            F.live=Link.driving() && !Menus;
            F.speed=float(Link.motion.kmh()/3.6);
            F.power=float(Link.lever.selected.power);F.brake=float(Link.lever.selected.brake);
        } else if(Run && !Home.active() && !Menus) {
            const auto& S=Run->state().currentSnapshot();
            F.live=S.phase==RunPhase::Ready || S.phase==RunPhase::Running || S.phase==RunPhase::Stopped || S.phase==RunPhase::Joining;
            F.speed=float(S.speedMps);F.power=float(S.appliedPower);F.brake=float(S.appliedBrake);
            const bool Moving=S.phase==RunPhase::Running;
            F.ideal=Moving?PadAim.update(S.speedMps,ot::game::AtsConfirm::distance(Run->state()),S.appliedBrake,S.accelMps2):-1.f;
            F.alarm=false;
            F.emergency=false;
            if(PadRunning && S.phase==RunPhase::Stopped)
                Pad->synth().knock(FMath::Clamp(float(FMath::Abs(PadAccel))*.75f,.08f,1.f));
            PadRunning=Moving;
            if(Moving)PadAccel=S.accelMps2;
        }
        if(!F.live)Pad->rest();
        else {
            for(const auto& T:World.Audio.Touch) {
                using ETouch=FOTRailAudio::FTouch;
                const int Clip=T.Kind==ETouch::Knock?-1:PadClips.find(TCHAR_TO_UTF8(*T.Clip));
                if(T.Kind==ETouch::Knock)Pad->synth().knock(T.Gain);
                else if(T.Kind==ETouch::Play)Pad->synth().play(Clip,T.Gain,T.Pitch);
                else Pad->synth().release(Clip);
            }
            Pad->feel(F,Dt);
        }
    }
    FString PendingPhoto;
    bool PreviousCut=false, PreviousJoin=false, PreviousDetach=false;
    float MeasureSec=50.f;

    // A saved tape carries the exact scenario digest. Resolve the previous
    // bundle only for a pre-revision tape or the original acceptance fixture.
    bool Switch(int Next,bool Legacy=false,const TArray<uint8>* Tape=nullptr,bool Play=false,bool PriorLimits=false,bool PreviousUno=false,bool YardOnly=false,bool ShortKosugi=false,bool OldKeiyo=false) {
        using namespace ot::data;
        if(PreviousUno && (!Tape || !ot::game::expansion::previousUnoAvailable(Next)))return false;
        TArray<uint8> File;
        const TCHAR* Name = Next==0 ? TEXT("Data/Slice/kurihama_zushi_slice.json") :
            Legacy ? TEXT("Data/Routes/yokosuka_sobu_network.json") : TEXT("Data/Routes/yokosuka_local.json");
        Status = TEXT("路線を読み込めません");
        if (!FFileHelper::LoadFileToArray(File, *FPaths::Combine(FPaths::ProjectDir(), Name))) return false;
        auto Pack = std::make_shared<ScenarioBundle>();
        std::vector<Diagnostic> Errors;
        auto Json = Bytes(File);
        if (!loadScenarioBundleFromJson(Json, *Pack, Errors)) return false;
        if (Next>=ot::game::TokyoSlot) {
            if (Legacy || !ot::game::appendTokyo(*Pack))return false;
            Json+=ot::game::TokyoRevision;
            if(Next>=ot::game::ChibaSlot) {
                if(!ot::game::appendChiba(*Pack))return false;
                Json+=ot::game::ChibaRevision;
                if(Next>=ot::game::DownSlot) {
                    if(!ot::game::appendDown(*Pack))return false;
                    Json+=ot::game::DownRevision;
                    if(Next>=ot::game::sotetsu::First) {
                        if(!ot::game::sotetsu::append(*Pack))return false;
                        Json+=ot::game::sotetsu::Revision;
                        if(Next>=ot::game::hapi::First){
                            if(!ot::game::hapi::append(*Pack))return false;
                            Json+=ot::game::hapi::Revision;
                            if(Next>=ot::game::sotetsu::ThroughFirst){
                                if(!ot::game::tokyu::append(*Pack))return false;
                                Json+=ot::game::tokyu::Revision;
                                if(Next>=ot::game::expansion::First){
                                    if(!ot::game::expansion::append(*Pack,PreviousUno))return false;
                                    Json+=ot::game::expansion::versionFor(Next,PreviousUno);
                                }
                            }
                        }
                    }
                }
            }
        }
        if(!Legacy && Next>0 && !PriorLimits && !ShortKosugi){
            // Try a pre-extension digest only when opening an existing tape.
            if(!ot::game::extendKosugi(*Pack))return false;
            Json+="/kosugi-6400-v1";
        }
        if(Next>ot::game::expansion::Last){
            if(!ot::game::expansion::appendTrials(*Pack,OldKeiyo))return false;
            Json+="/rc4-pilots-v1";
        }
        if (!validateScenarioBundle(*Pack).ok)return false;
        const size_t Slot = Next ? Next - 1 : 0;
        if (Slot >= Pack->services.size()) return false;
        const bool HondaRun=ot::game::honda::active(Pack->services[Slot]);
        if(const auto* run=ot::game::expansion::working(Pack->services[Slot].id))
            if(ot::game::expansion::revisedRegional(run->route) && !HondaRun)Json+="/regional-v1";
        // Opposite directions whose path or timetable moved must not
        // silently replay controls recorded on the old station grid.
        if(const auto* run=ot::game::expansion::working(Pack->services[Slot].id)){
            using R=ot::game::expansion::Route;
            if(ot::game::expansion::pilot(run->route) && run->route!=R::PilotZB &&
               run->route!=R::PilotZH && (int(run->route)-int(R::PilotZ0))%2==1)
                Json+="/mirrored-grid-v1";
        }
        if(HondaRun)Json+="/honda-6-4-v1";
        if (!Legacy && !PriorLimits) {
            if (!ot::game::applyRestrictions(*Pack,Pack->services[Slot]))return false;
            Json+="/route-limits-v1";
            if (!validateScenarioBundle(*Pack).ok)return false;
        }
        auto Candidate = Tape ?
            ot::game::RunSession::open(Pack,sha256Hex(Json),Pack->services[Slot].id,Bytes(*Tape),Play) :
            ot::game::RunSession::start(Pack, sha256Hex(Json), Pack->services[Slot].id,
            TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower()));
        if(!Candidate && Tape && HondaRun)
            return Switch(Next,Legacy,Tape,Play,PriorLimits,PreviousUno,YardOnly,ShortKosugi,true);
        if(!Candidate && Tape && !Legacy && Next>0 && !PriorLimits && !ShortKosugi)
            return Switch(Next,Legacy,Tape,Play,PriorLimits,PreviousUno,YardOnly,true,OldKeiyo);
        if (!Candidate) return false;
        if (YardOnly) {
            Yard=std::move(Candidate);Status.Empty();return true;
        }
        ReleaseControls();
        Run.swap(Candidate);
        ArmIncidents();
        Guide.build(Run->state().resolvedPath(),Run->state().service(),Run->state().nodeNames());
        Rate.reset();
        Timing.build(Guide,Run->state().resolvedPath(),Run->state().service());
        ++Generation;
        CurrentLimits=!Legacy && !PriorLimits;
        LimitBrake=false;
        Index = Next;
        Gallery = -1;
        Status.Empty();
        return true;
    }

    FString TestImportFile(const FString& RootDir, const FString& RelScenario) {
#if OT_WITH_BVE
        using namespace ot::bve;
        auto* Bve = FModuleManager::LoadModulePtr<IOTBve>(TEXT("OTBve"));
        if (!Bve) {
            return TEXT("{\"status\":\"module_missing\"}");
        }
        ImportRequest Request;
        Request.rootDirectoryPath = TCHAR_TO_UTF8(*RootDir);
        Request.scenarioRelativePath = TCHAR_TO_UTF8(*RelScenario);
        auto Result = Bve->Import(Request);
        const TCHAR* StatusStr = Result.status == ImportStatus::Ready ? TEXT("Ready")
            : (Result.status == ImportStatus::PreviewOnly ? TEXT("PreviewOnly") : TEXT("Rejected"));
        FString FirstCode;
        if (!Result.diagnostics.empty()) {
            FirstCode = U(Result.diagnostics.front().code);
        }
        bool StartedSession = false;
        if (Result.status == ImportStatus::Ready && Result.candidate) {
            auto Pack = std::make_shared<ot::data::ScenarioBundle>(std::move(*Result.candidate));
            auto Candidate = ot::game::RunSession::start(Pack, Result.parserVersion + "-" + Result.sourceHash,
                "local_service", TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower()));
            StartedSession = (Candidate != nullptr);
        }
        return FString::Printf(
            TEXT("{\"scenario\":\"%s\",\"status\":\"%s\",\"diagnostics\":%d,\"first_code\":\"%s\",\"session_ok\":%s}"),
            *JsonEscape(RelScenario), StatusStr, int(Result.diagnostics.size()), *JsonEscape(FirstCode),
            StartedSession ? TEXT("true") : TEXT("false"));
#else
        return TEXT("{\"status\":\"bve_disabled\"}");
#endif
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
            Status = Result.status == ImportStatus::PreviewOnly ? TEXT("プレビュー専用") : TEXT("取込拒否");
            if (!Result.diagnostics.empty()) {
                const auto& Error = Result.diagnostics.back();
                Status += FString::Printf(TEXT("  %s %d:%d %s  %s"), *U(Error.span.relativePath),
                    int(Error.span.line), int(Error.span.column), *U(Error.code), *U(Error.remediation));
            }
            return;
        }
        auto Pack = std::make_shared<ot::data::ScenarioBundle>(std::move(*Result.candidate));
        auto Candidate = ot::game::RunSession::start(Pack, Result.parserVersion + "-" + Result.sourceHash,
            "local_service", TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower()));
        if (!Candidate) return;
        ReleaseControls();
        Run.swap(Candidate);
        ArmIncidents();
        Guide.build(Run->state().resolvedPath(),Run->state().service(),Run->state().nodeNames());
        Rate.reset();
        Timing.build(Guide,Run->state().resolvedPath(),Run->state().service());
        ++Generation;
        CurrentLimits=LimitBrake=false;
        Index = -1;
        Gallery = -1;
        Status = TEXT("BVE  仮の性能曲線・時刻・形状");
#else
        Status = TEXT("BVE 無効");
#endif
    }

    bool FileAction(bool Save, bool Play, bool Previous=false) {
        if (!Run) return false;
        const auto& Id = Run->state().service().id;
        const auto Folder = FPaths::Combine(TestMode.IsEmpty() ? FPaths::ProjectSavedDir() : TestOutDir, TEXT("SaveGames"));
        FString Stem=U(Id);
        const bool Old=!Save && Index>0 && Index<8 && Stem.EndsWith(TEXT("_local")) &&
            (Previous || !IFileManager::Get().FileExists(*FPaths::Combine(Folder,Stem+TEXT(".otrun"))));
        if (Old)Stem.LeftChopInline(6);
        const auto Path = FPaths::Combine(Folder, Stem + TEXT(".otrun"));
        Status = TEXT("記録を使用できません");
        if (Save) {
            const auto Text = Run->save();
            if (Text.empty() || Text.size() > 64 * 1024 * 1024) return false;
            IFileManager::Get().MakeDirectory(*Folder, true);
            const auto Temp = Path + TEXT(".tmp");
            TArray<uint8> Buffer;
            Buffer.Append(reinterpret_cast<const uint8*>(Text.data()), int32(Text.size()));
            if (FFileHelper::SaveArrayToFile(Buffer, *Temp) && IFileManager::Get().Move(*Path, *Temp, true)) {
                Status = TEXT("保存しました");
                return true;
            }
            return false;
        }
        TArray<uint8> File;
        if (IFileManager::Get().FileSize(*Path) > 64 * 1024 * 1024 || !FFileHelper::LoadFileToArray(File, *Path)) return false;
        if (Old) {
            if (!Switch(Index,true,&File,Play))return false;
            Status=Play?TEXT("旧ダイヤを再生"):TEXT("旧ダイヤを再開");
            return true;
        }
        auto Candidate = ot::game::RunSession::open(Run->pack(), Run->hash(), Id, Bytes(File), Play);
        if (!Candidate && Index>=0) {
            if(ot::game::expansion::previousUnoAvailable(Index) && Switch(Index,false,&File,Play,false,true)){
                Status=Play?TEXT("旧版の宇野行きを再生"):TEXT("旧版の宇野行きを再開");
                return true;
            }
            if (!Switch(Index,false,&File,Play,true) && !Switch(Index,false,&File,Play,false))return false;
            Status=TEXT("保存時の速度設定を復元しました");
            return true;
        }
        if (!Candidate) return false;
        ReleaseControls();
        Run.swap(Candidate);
        ArmIncidents();
        Guide.build(Run->state().resolvedPath(),Run->state().service(),Run->state().nodeNames());
        Rate.reset();
        Timing.build(Guide,Run->state().resolvedPath(),Run->state().service());
        ++Generation;
        Status = Play ? TEXT("リプレイ") : TEXT("再開しました");
        return true;
    }

    void FinishTestAndExit(const FString& ReportFilename,bool RequestQuit=true) {
        TestFinished = true;
        FlushRenderingCommands();
        FPlatformProcess::Sleep(0.15f);

        ot::present::CaptureStats Stats;
        std::vector<ot::present::PresentSample> Presents;
        if (TestCaptureArmed) {
            Presents = ot::present::StopAndDrain(Stats);
            TestCaptureArmed = false;
        } else {
            Stats.source = "not_armed";
        }
        EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"window\",\"observations\":%u,\"hidden\":%u,\"inactive\":%u,\"backingScale100\":%u,\"changed\":%d}"),
            Stats.windowSamples,Stats.windowHidden,Stats.appInactive,Stats.backingScale100,int(Stats.outputChanged)));
        MarkFrame(FPlatformTime::Seconds(),true);
        const FPresentSummary Summary = WritePresentsCsv(TestOutDir, Presents);
        WriteRawCallbacks(TestOutDir,Stats);
        const double ElapsedWall = FPlatformTime::Seconds() - TestStartSec;

        EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"assetCheck\",\"meshesMissing\":%d,\"wavesMissing\":%d,\"channelsPlaying\":%d,\"motorVoice\":%d,\"motorSamples\":%u,\"motorHeard\":%u,\"startupMs\":%.3f}"),
            World.Fleet.Missing,World.Audio.Missing,World.Audio.Playing(),World.Audio.TractionVoice(),World.Audio.TractionMade(false),World.Audio.TractionMade(true),LoadMs));
        EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"announcements\",\"requests\":%d,\"loaded\":%d,\"issued\":%d,\"missing\":%d}"),
            World.Audio.VoiceRequests,World.Audio.VoiceReady,World.Audio.VoiceStarts,World.Audio.VoiceMissing));
        if (Frames.Rows.Num()) {
            const int32 Size=Frames.Rows.Num();
            const bool Ok=Frames.Write(TestOutDir);
            EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"renderFrames\",\"written\":%s,\"rows\":%d,\"omitted\":%d,\"scale\":%d,\"viewCells\":%d}"),
                Ok?TEXT("true"):TEXT("false"),Size,Frames.Omitted,Graphics.ScreenPercentage,Graphics.ViewDistanceTiles));
        }
        auto Setting=[](const TCHAR* Name) {
            auto* Var=IConsoleManager::Get().FindConsoleVariable(Name);
            return Var?Var->GetInt():-1;
        };
        EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"presentationSettings\",\"ceiling\":%d,\"vsync\":%d,\"scale\":%d,\"view\":%d,\"time\":%d,\"weather\":%d,\"foliage\":%d}"),
            Setting(TEXT("t.MaxFPS")),Setting(TEXT("r.VSync")),Setting(TEXT("r.ScreenPercentage")),
            View,int(TimeOfDay),int(Weather),Graphics.Foliage));
        EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"aaSettings\",\"aa\":%d,\"quality\":%d,\"algorithm\":%d,\"taau\":%d,\"bloom\":%d,\"shadows\":%d,\"maxCSM\":%d}"),
            Setting(TEXT("r.DefaultFeature.AntiAliasing")),Setting(TEXT("r.PostProcessAAQuality")),
            Setting(TEXT("r.TemporalAA.Algorithm")),Setting(TEXT("r.TemporalAA.Upsampling")),
            Setting(TEXT("r.BloomQuality")),int(World.DynamicShadows()),Setting(TEXT("r.Shadow.MaxCSMResolution"))));
#if PLATFORM_MAC
        EventLogJson.Add(FString::Printf(
            TEXT("{\"event\":\"metalSubmission\",\"iris\":%d,\"drawBatch\":%d,\"outstandingBytes\":%d,\"threadLag\":%d,\"nullrhi\":%d}"),
            int(World.UsesBakedShadows()),Setting(TEXT("rhi.Metal.CommandBufferCommitThreshold")),
            Setting(TEXT("rhi.Metal.MaxOutstandingAsyncTexUploads")),Setting(TEXT("r.OneFrameThreadLag")),int(GUsingNullRHI)));
#endif
        FString ServicesArr = FString::Join(ServiceLogJson, TEXT(","));
        FString EventsArr = FString::Join(EventLogJson, TEXT(","));
        FString BveArr = FString::Join(BveLogJson, TEXT(","));

        const auto* Snap = Run ? &Run->state().currentSnapshot() : nullptr;
        const FString Json = FString::Printf(
            TEXT("{\n")
            TEXT("  \"test_mode\": \"%s\",\n")
            TEXT("  \"build_config\": \"%s\",\n")
            TEXT("  \"rhi\": \"%s\",\n")
            TEXT("  \"gpu\": \"%s\",\n")
            TEXT("  \"elapsed_wall_s\": %.3f,\n")
            TEXT("  \"ticks_rendered\": %d,\n")
            TEXT("  \"final_service\": \"%s\",\n")
            TEXT("  \"final_phase\": %d,\n")
            TEXT("  \"final_path_m\": %.4f,\n")
            TEXT("  \"final_car_count\": %d,\n")
            TEXT("  \"final_call_index\": %d,\n")
            TEXT("  \"save_ok\": %s,\n")
            TEXT("  \"load_ok\": %s,\n")
            TEXT("  \"replay_ok\": %s,\n")
            TEXT("  \"atc_ok\": %s,\n")
            TEXT("  \"pause_ok\": %s,\n")
            TEXT("  \"door_cut_observed\": %s,\n")
            TEXT("  \"door_cut_cleared\": %s,\n")
            TEXT("  \"join_prompt_observed\": %s,\n")
            TEXT("  \"join_succeeded\": %s,\n")
            TEXT("  \"warmup_s\": %.3f,\n")
            TEXT("  \"warmup_peak_gt_ms\": %.3f,\n")
            TEXT("  \"warmup_peak_rt_ms\": %.3f,\n")
            TEXT("  \"warmup_peak_gpu_ms\": %.3f,\n")
            TEXT("  \"presented_frames\": %llu,\n")
            TEXT("  \"present_source\": \"%s\",\n")
            TEXT("  \"present_hw_timestamps\": %llu,\n")
            TEXT("  \"present_cb_timestamps\": %llu,\n")
            TEXT("  \"present_dropped\": %llu,\n")
            TEXT("  \"unpresented_drawables\": %llu,\n")
            TEXT("  \"drawable_width\": %u,\n")
            TEXT("  \"drawable_height\": %u,\n")
            TEXT("  \"present_avg_fps\": %.3f,\n")
            TEXT("  \"present_low_1pct_fps\": %.3f,\n")
            TEXT("  \"present_p95_ms\": %.3f,\n")
            TEXT("  \"present_p99_ms\": %.3f,\n")
            TEXT("  \"present_max_ms\": %.3f,\n")
            TEXT("  \"present_over_100ms\": %d,\n")
            TEXT("  \"tile_swaps\": %d,\n")
            TEXT("  \"max_tile_swap_ms\": %.3f,\n")
            TEXT("  \"quality_preset\": %d,\n")
            TEXT("  \"graphics_save_restore_ok\": %s,\n")
            TEXT("  \"draw_calls_last\": %s,\n")
            TEXT("  \"primitives_last\": %s,\n")
            TEXT("  \"peak_physical_mib\": %.2f,\n")
            TEXT("  \"forward_shading\": %s,\n")
            TEXT("  \"services\": [%s],\n")
            TEXT("  \"events\": [%s],\n")
            TEXT("  \"bve\": [%s]\n")
            TEXT("}\n"),
            *JsonEscape(TestMode),
            BuildConfigName(),
            GDynamicRHI ? GDynamicRHI->GetName() : TEXT("None"),
            *JsonEscape(GRHIAdapterName),
            ElapsedWall,
            TestTicks,
            Run ? *JsonEscape(U(Run->state().service().id)) : TEXT(""),
            Snap ? int(Snap->phase) : -1,
            Snap ? Snap->pathM : 0.0,
            Snap ? int(Snap->carCount) : 0,
            Snap ? int(Snap->callIndex) : -1,
            SaveOk ? TEXT("true") : TEXT("false"),
            LoadOk ? TEXT("true") : TEXT("false"),
            ReplayOk ? TEXT("true") : TEXT("false"),
            AtcOk ? TEXT("true") : TEXT("false"),
            PauseOk ? TEXT("true") : TEXT("false"),
            DoorCutObserved ? TEXT("true") : TEXT("false"),
            DoorCutCleared ? TEXT("true") : TEXT("false"),
            JoinPromptObserved ? TEXT("true") : TEXT("false"),
            JoinSucceeded ? TEXT("true") : TEXT("false"),
            WarmupSec,
            WarmupPeakGtMs,
            WarmupPeakRtMs,
            WarmupPeakGpuMs,
            static_cast<unsigned long long>(Summary.Count),
            UTF8_TO_TCHAR(Stats.source.c_str()),
            static_cast<unsigned long long>(Stats.hwTimestampCount),
            static_cast<unsigned long long>(Stats.callbackTimestampCount),
            static_cast<unsigned long long>(Stats.droppedCount),
            static_cast<unsigned long long>(Stats.unpresentedCount),
            Stats.lastDrawableWidth,
            Stats.lastDrawableHeight,
            Summary.AvgFps,
            Summary.Low1PctFps,
            Summary.P95Ms,
            Summary.P99Ms,
            Summary.MaxMs,
            Summary.Over100Ms,
            World.TileSwapCount(),
            World.MaxTileSwapMs(),
            int(Graphics.Preset),
            GraphicsSaveRestoreOk ? TEXT("true") : TEXT("false"),
            LastDrawCalls > 0 ? *FString::FromInt(LastDrawCalls) : TEXT("null"),
            LastPrimitives > 0 ? *FString::FromInt(LastPrimitives) : TEXT("null"),
            static_cast<double>(PeakPhysicalBytes) / (1024.0 * 1024.0),
            (IConsoleManager::Get().FindConsoleVariable(TEXT("r.ForwardShading")) && IConsoleManager::Get().FindConsoleVariable(TEXT("r.ForwardShading"))->GetInt() != 0) ? TEXT("true") : TEXT("false"),
            *ServicesArr,
            *EventsArr,
            *BveArr);

        FFileHelper::SaveStringToFile(Json, *FPaths::Combine(TestOutDir, ReportFilename), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        if(RequestQuit)FGenericPlatformMisc::RequestExit(false);
    }
};

AOTDriveMode::AOTDriveMode() {
    DefaultPawnClass = nullptr;
    HUDClass = AOTDriveHUD::StaticClass();
    PrimaryActorTick.bCanEverTick = true;
}

void AOTDriveMode::BeginPlay() {
    Super::BeginPlay();
    const double Start=FPlatformTime::Seconds();
    Drive = MakeShared<FOTDrive>();
    FParse::Value(FCommandLine::Get(), TEXT("OTDriveTest="), Drive->TestMode);
#if PLATFORM_MAC && !WITH_EDITOR
    if(Drive->TestMode.IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("OTGuardPlay"))) {
        FString Isolated;
        Drive->GuardPlay=FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Isolated) &&
            !Isolated.IsEmpty() && FParse::Value(FCommandLine::Get(),TEXT("OTDriveOut="),Drive->TestOutDir) &&
            !Drive->TestOutDir.IsEmpty();
    }
#endif
#include "Drive/CheckWeatherMenu.inl"
    const bool PlayCheck=Drive->TestMode==TEXT("playcheck");
    const bool LinkTest=Drive->TestMode==TEXT("unolink") || Drive->TestMode==TEXT("wheel");
    const bool Prepare=Drive->TestMode.IsEmpty() || Drive->TestMode==TEXT("startup") || PlayCheck;
    const bool MenuTest=Drive->TestMode==TEXT("menubench");
    Drive->Switch(Prepare?ot::game::ChibaSlot:MenuTest?ot::game::ChibaSlot+1:Drive->TestMode==TEXT("front")?8:0);
    if(Drive->TestMode==TEXT("soundmix")) {
        // NonRealtimeAudioRenderer can run with NullRHI. Reject an old
        // launcher before loading any scenery or touching a real device.
        if(!GUsingNullRHI || FApp::CanEverRender() ||
           !FParse::Param(FCommandLine::Get(),TEXT("nullrhi")) ||
           !FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio")) ||
           !FParse::Value(FCommandLine::Get(),TEXT("OTDriveOut="),Drive->TestOutDir) ||
           Drive->TestOutDir.IsEmpty() || !Drive->Run) {
            Drive.Reset();
            FGenericPlatformMisc::RequestExit(false);
            return;
        }
        Drive->HideHud=true;
        Drive->World.Quiet=true;
        Drive->World.Init(GetWorld(),true);
        Drive->LastTime=Drive->TestStartSec=FPlatformTime::Seconds();
        Drive->LoadMs=1.e3*(Drive->LastTime-Start);
        // Only this non-realtime renderer is paced here. The train still
        // advances at 60 Hz using the offline mixer's own clock.
        if(auto* Cap=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
            Cap->Set(30.f,ECVF_SetByCode);
        return;
    }
    const auto Typeface=[this](const TCHAR* Latin,const TCHAR* Japanese)->UFont* {
        const auto Dir=FPaths::Combine(FPaths::ProjectDir(),TEXT("Data/Fonts"));
        const auto File=FPaths::Combine(Dir,Latin);
        if (!IFileManager::Get().FileExists(*File))return nullptr;
        auto* Face=NewObject<UFont>(this,NAME_None,RF_Transient);
        Face->FontCacheType=EFontCacheType::Runtime;
        Face->LegacyFontName=FName(TEXT("Regular"));
        Face->CompositeFont=FCompositeFont(Face->LegacyFontName,File,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        if (Japanese) {
            const auto JP=FPaths::Combine(Dir,Japanese);
            if (!IFileManager::Get().FileExists(*JP))return nullptr;
            auto& Sub=Face->CompositeFont.SubTypefaces.AddDefaulted_GetRef();
            Sub.Typeface.AppendFont(Face->LegacyFontName,JP,EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
            Sub.CharacterRanges.Add(FInt32Range::Inclusive(0x2e80,0x9fff));
            Sub.CharacterRanges.Add(FInt32Range::Inclusive(0xf900,0xfaff));
            Sub.CharacterRanges.Add(FInt32Range::Inclusive(0xff00,0xffef));
        }
        return Face;
    };
    BodyFont=Typeface(TEXT("Inter-SemiBold.ttf"),TEXT("NotoSansJP-Medium.otf"));
    CaptionFont=Typeface(TEXT("Inter-SemiBold.ttf"),TEXT("NotoSansJP-Bold.otf"));
    SpeedFont=Typeface(TEXT("Inter-Bold.ttf"),nullptr);
    if (!Drive->TestMode.IsEmpty())Drive->EventLogJson.Add(FString::Printf(
        TEXT("{\"event\":\"typefaces\",\"body\":%s,\"caption\":%s,\"speed\":%s}"),
        BodyFont?TEXT("true"):TEXT("false"),CaptionFont?TEXT("true"):TEXT("false"),SpeedFont?TEXT("true"):TEXT("false")));
    Drive->World.Init(GetWorld());
    Drive->OpenPad();
    Drive->World.Quiet=Drive->TestMode.IsEmpty() || Drive->TestMode==TEXT("runall") || Drive->TestMode==TEXT("guide") || Drive->TestMode==TEXT("transfers") || Drive->TestMode==TEXT("ofuna");
    Drive->World.ShowRuler=Drive->TestMode==TEXT("m6gallery");
    if (Drive->TestMode.IsEmpty()) {
        if (Drive->LoadGraphicsSettings()) Drive->World.ApplyQuality(Drive->Graphics);
        Drive->ApplyResolution();
        Drive->LoadSky();
    }
    // Pictures of the list, locked or open. Snow is the weather of the day.
    else if(FParse::Param(FCommandLine::Get(),TEXT("OTGuided"))){
        ot::weather::License Known;
        if(FParse::Param(FCommandLine::Get(),TEXT("OTUnlocked")))Known.unlock();
        Drive->Home.guide(Known,EOTWeather::Snow);
    }
    ot::hdr::Prepare();
    if(FParse::Param(FCommandLine::Get(),TEXT("OTHdr")))Drive->HdrOutput=1;
    // Never restored from the settings file: a restart always brings back
    // the ordinary picture if a display does not cope with it.
    if(Drive->HdrOutput==1 && ot::hdr::Offered())ot::hdr::Request(true);
    Drive->World.ApplyEnvironment(Drive->TimeOfDay, Drive->Weather);
    Camera = GetWorld()->SpawnActor<ACameraActor>();
    if (auto* PC = GetWorld()->GetFirstPlayerController()) {
        PC->bAutoManageActiveCameraTarget = false;
        PC->SetViewTarget(Camera);
    }
    if (Prepare || LinkTest || Drive->TestMode==TEXT("front") || Drive->TestMode==TEXT("maptest") || Drive->TestMode==TEXT("touchbar")) {
        Drive->OpenTitle(false);
        if (Prepare && Drive->DeparturesLoaded) Drive->Home.choose(Drive->Home.rowFor(ot::game::ChibaSlot));
        if(!Prepare)Drive->DisplayTrain(Camera);
    }
    Drive->LastTime = FPlatformTime::Seconds();
    Drive->LoadMs=1.e3*(Drive->LastTime-Start);

    // Test files never replace a player save or graphics profile.
    if (!Drive->TestMode.IsEmpty()) {
        if (!FParse::Value(FCommandLine::Get(), TEXT("OTDriveOut="), Drive->TestOutDir) || Drive->TestOutDir.IsEmpty()) {
            Drive->TestOutDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("DriveTest"));
        }
        IFileManager::Get().MakeDirectory(*Drive->TestOutDir, true);
        FParse::Value(FCommandLine::Get(), TEXT("OTBveTestDir="), Drive->BveTestDir);
#if PLATFORM_MAC && !WITH_EDITOR
        // A direct test launch need not be active in macOS. Request normal
        // activation ONCE before warm-up, never reclaim focus during a run.
        if(FParse::Param(FCommandLine::Get(),TEXT("OTShowProbe")))
            FPlatformApplicationMisc::ActivateApplication();
#endif
        float ParsedWarmup = 60.0f;
        if (FParse::Value(FCommandLine::Get(), TEXT("OTWarmupSec="), ParsedWarmup)) {
            Drive->WarmupSec = FMath::Max(0.0, static_cast<double>(ParsedWarmup));
        }
        Drive->TestStartSec = FPlatformTime::Seconds();
        FParse::Value(FCommandLine::Get(),TEXT("OTMeasureSec="),Drive->MeasureSec);
        if(Drive->TestMode==TEXT("startup") && FParse::Value(FCommandLine::Get(),TEXT("OTTitleSeconds="),Drive->TitleSeconds))
            Drive->TitleSeconds=FMath::Clamp(Drive->TitleSeconds,0,30);
        int32 Preset=0;
        if (FParse::Value(FCommandLine::Get(),TEXT("OTPreset="),Preset)) {
            Drive->Graphics=FOTGraphicsSettings::FromPreset(static_cast<EOTQualityPreset>(FMath::Clamp(Preset,0,3)));
            Drive->World.ApplyQuality(Drive->Graphics);
        }
        // A/B switches for measurements, e.g. -OTSet=r.BloomQuality:0+r.EarlyZPass:2
        FString Sets;
        if(FParse::Value(FCommandLine::Get(),TEXT("OTSet="),Sets))Drive->ProbeSets=Sets;
        int32 Size=0;
        if (FParse::Value(FCommandLine::Get(),TEXT("OTScale="),Size)) {
            Drive->Graphics.ScreenPercentage=FMath::Clamp(Size,50,100);
            Drive->World.ApplyQuality(Drive->Graphics);
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("OTTAAU"))) {
            Drive->Graphics.TemporalUpsampling=ot::settings::temporalPair(Drive->Graphics);
            Drive->World.ApplyQuality(Drive->Graphics);
        }
        // Throttle the offline photographer, never a performance route.
        if (Drive->TestMode==TEXT("chiba") || Drive->TestMode==TEXT("gates") || Drive->TestMode==TEXT("landmarks") || Drive->TestMode==TEXT("tokyo") ||
            Drive->TestMode==TEXT("uitour") || Drive->TestMode==TEXT("extension") || Drive->TestMode==TEXT("navlook") || Drive->TestMode==TEXT("rate") || Drive->TestMode==TEXT("handles") || Drive->TestMode==TEXT("controls") || Drive->TestMode==TEXT("regional") ||
            Drive->TestMode==TEXT("traffic") || Drive->TestMode==TEXT("maptest") || Drive->TestMode==TEXT("runall") ||
            Drive->TestMode==TEXT("weather12") || Drive->TestMode==TEXT("weather20") || Drive->TestMode==TEXT("sequence") || Prepare || MenuTest || LinkTest) {
            // Saving a PNG every other simulation tick competes for time
            // with the Metal driver on an integrated Mac. Let the recorder
            // idle between writes. Game time, playback FPS, and the external
            // frame / host watchdogs are independent of this offline cap.
            const bool PacingLink=Drive->TestMode==TEXT("unolink") &&
                (FParse::Param(FCommandLine::Get(),TEXT("OTLinkFilm")) ||
                 FParse::Param(FCommandLine::Get(),TEXT("OTLinkSlow")));
            Drive->Graphics.MaxFps=Drive->TitleSeconds?30:PacingLink?2:9;
            Drive->World.ApplyQuality(Drive->Graphics);
        }
        if (Drive->TestMode==TEXT("film")) {
            FApp::SetUseFixedTimeStep(true);
            FApp::SetFixedDeltaTime(1./30.);
            Drive->World.Quiet=true;
        } else if (Prepare || MenuTest || Drive->TestMode==TEXT("touchbar")) {
            Drive->World.Quiet=true;
        } else if (Drive->TestMode==TEXT("front")) {
            Drive->World.Quiet=true;
            Drive->TestCaptureArmed=ot::present::StartCapture();
        } else if (Drive->TestMode==TEXT("descent")) {
            Drive->Monitor.Open();
            if (!Drive->Switch(8) || !Drive->Run->setAutomatic(true)) {
                Drive->FinishTestAndExit(TEXT("switch_failed_report.json"));
                return;
            }
            Drive->World.Quiet=true;
            Drive->ShowTelemetry=!FParse::Param(FCommandLine::Get(),TEXT("OTCompact"));
            Drive->WarmupSec=FMath::Max(6.,Drive->WarmupSec);
            int32 Limit=0;
            if (FParse::Value(FCommandLine::Get(),TEXT("OTCeiling="),Limit)) {
                Drive->Graphics.MaxFps=FMath::Clamp(Limit,0,120);
                Drive->World.ApplyQuality(Drive->Graphics);
            }
        } else if (Drive->TestMode==TEXT("bench12") || Drive->TestMode == TEXT("bench6") || Drive->TestMode==TEXT("benchshort")) {
            int32 Route=1,View=0,Time=1,Weather=0,Ceiling=0;
            FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),Route);
            FParse::Value(FCommandLine::Get(),TEXT("OTView="),View);
            FParse::Value(FCommandLine::Get(),TEXT("OTTime="),Time);
            FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),Weather);
            FParse::Value(FCommandLine::Get(),TEXT("OTCeiling="),Ceiling);
            Drive->Monitor.Open();
            if (!Drive->Switch(FMath::Clamp(Route,1,ot::game::expansion::LastTrial))) {
                Drive->FinishTestAndExit(TEXT("switch_failed_report.json"));return;
            }
            Drive->View=FMath::Clamp(View,0,2);
            Drive->TimeOfDay=static_cast<EOTTimeOfDay>(FMath::Clamp(Time,0,3));
            Drive->Weather=ot::weather::fromId(Weather);
            int32 Study=0;
            float Detail=0.f,MeshDetail=0.f;
            FParse::Value(FCommandLine::Get(),TEXT("OTShadowStudy="),Study);
            FParse::Value(FCommandLine::Get(),TEXT("OTInstanceScale="),Detail);
            FParse::Value(FCommandLine::Get(),TEXT("OTMeshScale="),MeshDetail);
            if(Study==1)Drive->Graphics.Shadows=false;
            Drive->Graphics.MaxFps=FMath::Clamp(Ceiling,0,120);
            Drive->World.ApplyQuality(Drive->Graphics);
            Drive->World.ApplyDiagnostic(Study,Detail,MeshDetail,FParse::Param(FCommandLine::Get(),TEXT("OTWithoutBloom")));
            Drive->World.ApplyEnvironment(Drive->TimeOfDay,Drive->Weather);
            Drive->ShowTelemetry=!FParse::Param(FCommandLine::Get(),TEXT("OTCompact"));
        } else {
            Drive->Switch(0); // g1_local_113_mix
            Drive->TestCaptureArmed = ot::present::StartCapture();
        }
    }
    if(Prepare) {
        if(PlayCheck)Drive->TestCaptureArmed=ot::present::StartCapture();
        Drive->Monitor.Open();
        auto* Enabled=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ShaderPipelineCache.Enabled"));
        Drive->CacheEnabled=Enabled && Enabled->GetInt()>0;
        Drive->Startup.open(FPlatformTime::Seconds(),FShaderPipelineCache::NumPrecompilesRemaining());
    }
}

void AOTDriveMode::EndPlay(const EEndPlayReason::Type Reason) {
    if (Drive) {
        Drive->SaveIntervals(FPlatformTime::Seconds(),true);
        if(Drive->GuardPlay)Drive->MarkFrame(FPlatformTime::Seconds(),true);
        if (Drive->TestCaptureArmed) {
            ot::present::CaptureStats Ignored;
            ot::present::StopAndDrain(Ignored);
            Drive->TestCaptureArmed = false;
        }
#if PLATFORM_MAC
        Drive->WindowFocus(true);
        Drive->QualityBar.Hide();
#endif
        Drive->Pad.reset();
        Drive->Monitor.Close();
        Drive->World.Close();
    }
    Drive.Reset();
    Super::EndPlay(Reason);
}

void AOTDriveMode::Tick(float DeltaSeconds) {
    Super::Tick(DeltaSeconds);
    if (!Drive) return;
    auto& D = *Drive;
    D.World.AnnouncementMode=D.AnnouncementMode;
    // Pace AppKit inspection separately to preserve the real t.MaxFPS and
    // output dimensions produced by each button. Never used for scoring.
    if(D.TestMode==TEXT("touchbar")) {
        const double Remaining=1./9.-(FPlatformTime::Seconds()-D.LastTime);
        if(Remaining>0.)FPlatformProcess::Sleep(float(Remaining));
    }
    const double Now = FPlatformTime::Seconds();
    const double Elapsed = Now - D.LastTime;
    D.LastTime = Now;
    D.SamplePerf(Elapsed,Now);
    D.SaveIntervals(Now);
    if(D.Departure.pending() && D.TestMode==TEXT("maptest") && D.Run){
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"cabEntry\",\"remaining\":%d,\"wallMS\":%.3f,\"tick\":%llu}"),
            D.Departure.pending(),Elapsed*1000.,static_cast<unsigned long long>(D.Run->state().currentSnapshot().tick)));
    }
    const double CabSeconds=D.Departure.sample(Elapsed);

    if (auto* Client=GetWorld()->GetGameViewport()) {
        if (Client->Viewport) {
            D.OutputPx=Client->Viewport->GetSizeXY();
#if PLATFORM_WINDOWS
            if(D.TestCaptureArmed && Client->Viewport->GetViewportRHI().IsValid())
                ot::present::PollSwapChain(Client->Viewport->GetViewportRHI()->GetNativeSwapChain());
#endif
        }
    }
    D.LastGtMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
    D.LastRtMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
    D.LastGpuMs = GDynamicRHI && !GUsingNullRHI ? FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()) : 0.0;
    D.LastDrawCalls = GNumDrawCallsRHI[0];
    D.LastPrimitives = GNumPrimitivesDrawnRHI[0];
    if(D.GuardPlay) {
        ++D.TestTicks;
        D.MarkFrame(Now);
    }
    // macOS memory probes involve OS calls. Share a 4 Hz sample with trace/HUD.
    if (Now-D.MemorySampleSec>=.25 || !D.CurrentPhysicalBytes) {
        D.MemorySampleSec=Now;
        if(D.Monitor.Installed())D.Monitor.Thermal=ot::present::ThermalState();
        D.CurrentPhysicalBytes=FPlatformMemory::GetStats().UsedPhysical;
        D.PeakPhysicalBytes=FMath::Max(D.PeakPhysicalBytes,D.CurrentPhysicalBytes);
    }

#include "Drive/PreparationStep.inl"
    static const bool HdrLive=FParse::Param(FCommandLine::Get(),TEXT("OTHdrLive"));
    if(HdrLive && ot::hdr::Offered()){
        const int Want=int(FPlatformTime::Seconds()/6.)%2;
        if(Want!=D.HdrOutput){D.HdrOutput=Want;ot::hdr::Request(Want==1);}
    }
    void* PaneHandle=nullptr;
    if(auto* Screen=GetWorld()->GetGameViewport())if(const auto Pane=Screen->GetWindow())
        if(const auto Native=Pane->GetNativeWindow())PaneHandle=Native->GetOSWindowHandle();
    ot::hdr::Tick(PaneHandle);
#include "Drive/ScreenStep.inl"
    if (!D.TestMode.IsEmpty()) {
        if (D.TestFinished || !D.Run) return;
        if(D.TestMode==TEXT("startup")) {
            const bool Good=D.PrepLogged && D.Startup.completed()==ot::startup::Preparation::Steps &&
                            D.Home.active() && D.Index==ot::game::ChibaSlot && D.Run->state().currentSnapshot().tick==0;
            if(Good && D.TitleSeconds){
                // Exclude preparation, screenshot readback and render queue warm-up.
                D.MarkFrame(Now);
                D.DisplayTrain(Camera);
                ++D.TestTicks;
                if(D.TitleStart<0.){
                    if(++D.SettleFrames<15)return;
                    D.TitleStart=Now;
                    D.TestCaptureArmed=ot::present::StartCapture();
                    D.SaveIntervals(Now);
                }
                if(Now-D.TitleStart<D.TitleSeconds)return;
                D.SaveIntervals(Now,true);
            }
            D.FinishTestAndExit(Good?TEXT("startup_report.json"):TEXT("startup_failed_report.json"));
            return;
        }
        ++D.TestTicks;
        D.MarkFrame(Now);

        auto RequestShot = [&](const TCHAR* Filename) {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(D.TestOutDir, Filename), false, false);
        };

        bool Passed=false;
        [&]() OT_CHECK_BODY {
#include "Drive/CheckBenchmark.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckChiba.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckRegional.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckExtension.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckSoundMix.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckFilm.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckSequence.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckUnoLink.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckGates.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckLandmarks.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckMap.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckTokyo.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckControls.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckHandles.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckRate.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckUiTour.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckScreens.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckNavLook.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckPlay.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckIncident.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckFront.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckDescent.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/PhotoDrive.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckFleetReview.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckTraffic.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckRuns.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CheckBoards.inl"
        Passed=true;}();if(!Passed)return;
        Passed=false;[&]() OT_CHECK_BODY {
#include "Drive/CabRide.inl"
        Passed=true;}();if(!Passed)return;
        if (D.TestMode == TEXT("launch")) {
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM, D.LastGtMs, D.LastRtMs, D.LastGpuMs);
            if (D.TestTicks == 20) {
                RequestShot(TEXT("01_cab_hud.png"));
            } else if (D.TestTicks == 35) {
                D.View = 1;
            } else if (D.TestTicks == 45) {
                RequestShot(TEXT("02_exterior.png"));
            } else if (D.TestTicks == 55) {
                D.View = 2;
            } else if (D.TestTicks == 65) {
                RequestShot(TEXT("03_cabin.png"));
            } else if (D.TestTicks == 75) {
                D.Gallery = 0;
            } else if (D.TestTicks == 85) {
                RequestShot(TEXT("04_gallery_113.png"));
            } else if (D.TestTicks == 95) {
                D.Gallery = 1;
                D.Angle += 0.55f;
                D.Radius = 1550.f;
            } else if (D.TestTicks == 105) {
                RequestShot(TEXT("05_gallery_e217.png"));
            } else if (D.TestTicks == 115) {
                D.Gallery = 2;
                D.Angle += 0.55f;
            } else if (D.TestTicks == 125) {
                RequestShot(TEXT("06_gallery_e235.png"));
            } else if (D.TestTicks == 135) {
                D.Gallery = -1;
                D.View = 0;
                for (int Idx = 0; Idx < 8; ++Idx) {
                    if (D.Switch(Idx) && D.Run) {
                        const auto& Sim = D.Run->state();
                        const auto& Snap = Sim.currentSnapshot();
                        D.ServiceLogJson.Add(FString::Printf(
                            TEXT("{\"index\":%d,\"serviceId\":\"%s\",\"cars\":%d,\"era\":\"%s\"}"),
                            Idx, *JsonEscape(U(Sim.service().id)), int(Snap.carCount), *JsonEscape(U(Sim.service().era))));
                    }
                }
                D.Switch(0);
            } else if (D.TestTicks >= 140 && D.TestTicks < 160) {
                ot::sim::Command Cmd;
                Cmd.throttle = 0.8;
                D.LastThrottle = 0.8f;
                D.LastBrake = 0.0f;
                D.Run->advance(FMath::Min(Elapsed, 0.05), Cmd);
            } else if (D.TestTicks == 160) {
                const auto& S = D.Run->state().currentSnapshot();
                D.Run->signal(ot::sim::SignalMode::Atc, S.limitMps);
                const bool OnAtc = (D.Run->state().currentSnapshot().mode == ot::sim::SignalMode::Atc);
                D.Run->signal(ot::sim::SignalMode::Normal, std::nullopt);
                const bool OffAtc = (D.Run->state().currentSnapshot().mode == ot::sim::SignalMode::Normal);
                D.AtcOk = OnAtc && OffAtc;

                ot::sim::Command PauseCmd;
                PauseCmd.pauseToggle = true;
                D.Run->advance(0.0, PauseCmd);
                const bool IsPaused = (D.Run->state().currentSnapshot().phase == ot::sim::RunPhase::Paused);
                D.Run->advance(0.0, PauseCmd);
                const bool IsResumed = (D.Run->state().currentSnapshot().phase != ot::sim::RunPhase::Paused);
                D.PauseOk = IsPaused && IsResumed;

                D.SaveOk = D.FileAction(true, false);
                D.LoadOk = D.FileAction(false, false);
                D.ReplayOk = D.FileAction(false, true);

                if (!D.BveTestDir.IsEmpty()) {
                    D.BveLogJson.Add(D.TestImportFile(FPaths::Combine(D.BveTestDir, TEXT("ready")), TEXT("scenario.txt")));
                    D.BveLogJson.Add(D.TestImportFile(FPaths::Combine(D.BveTestDir, TEXT("preview")), TEXT("scenario.txt")));
                    D.BveLogJson.Add(D.TestImportFile(FPaths::Combine(D.BveTestDir, TEXT("rejected")), TEXT("scenario.txt")));
                }
            } else if (D.TestTicks >= 175 && (ot::present::PresentedCount() >= 150 || D.TestTicks >= 260)) {
                D.FinishTestAndExit(TEXT("drive_report.json"));
                return;
            }
            D.World.ShortTurn=D.Run->curtailed();
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
            return;
        }

        if (D.TestMode == TEXT("m6gallery")) {
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM, D.LastGtMs, D.LastRtMs, D.LastGpuMs);
            if (D.TestTicks == 10) { D.Gallery = 0; D.Angle = -0.58f; D.Radius = 1520.f; }
            else if (D.TestTicks == 22) { RequestShot(TEXT("m6_01_113_front34.png")); }
            else if (D.TestTicks == 32) { D.Gallery = 1; D.Angle = -0.58f; D.Radius = 1520.f; }
            else if (D.TestTicks == 44) { RequestShot(TEXT("m6_02_e217_front34.png")); }
            else if (D.TestTicks == 54) { D.Gallery = 2; D.Angle = -0.58f; D.Radius = 1520.f; }
            else if (D.TestTicks == 66) { RequestShot(TEXT("m6_03_e235_front34.png")); }
            else if (D.TestTicks == 76) { D.Gallery = 1; D.Angle = -1.55f; D.Radius = 1850.f; }
            else if (D.TestTicks == 88) { RequestShot(TEXT("m6_04_e217_side_1mcalib.png")); }
            else if (D.TestTicks == 98) { D.Gallery = -1; D.Switch(4); D.View = 1; }
            else if (D.TestTicks == 112) { RequestShot(TEXT("m6_05_mixed_consist_exterior.png")); }
            else if (D.TestTicks == 122) { D.Switch(0); D.View = 0; D.LastThrottle = 0.6f; D.LastBrake = 0.0f; }
            else if (D.TestTicks == 136) { RequestShot(TEXT("m6_06_cab_console_720p.png")); }
            else if (D.TestTicks >= 150) {
                D.FinishTestAndExit(TEXT("m6gallery_report.json"));
                return;
            }
            D.World.ShortTurn=D.Run->curtailed();
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
            return;
        }

        if (D.TestMode == TEXT("weather12") || D.TestMode == TEXT("weather20")) {
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM, D.LastGtMs, D.LastRtMs, D.LastGpuMs);
            static const TCHAR* kTimeNames[] = {TEXT("morning"), TEXT("day"), TEXT("evening"), TEXT("night")};
            const bool FullWeather=D.TestMode==TEXT("weather20");
            const int32 SkyCount=FullWeather?ot::weather::Count:3;
            const int32 FramesPerSet=4*SkyCount*14;
            const int32 Slot = (D.TestTicks - 10) / 14;
            const int32 Phase = (D.TestTicks - 10) % 14;
            if (D.TestTicks >= 10 && Slot >= 0 && Slot < 4*SkyCount) {
                const int32 Ti = Slot / SkyCount;
                const int32 Wi = Slot % SkyCount;
                if (Phase == 0) {
                    D.TimeOfDay = static_cast<EOTTimeOfDay>(Ti);
                    D.Weather = static_cast<EOTWeather>(Wi);
                    D.World.ApplyEnvironment(D.TimeOfDay, D.Weather);
                } else if (Phase == 8) {
                    const FString Name = FString::Printf(TEXT("cond_%02d_%s_%s.png"), Slot + 1, kTimeNames[Ti], UTF8_TO_TCHAR(ot::weather::get(ot::weather::fromId(Wi)).key));
                    RequestShot(*Name);
                }
            } else if (D.TestTicks == FramesPerSet+17) {
                // Verify graphics preset save/restore cycle
                D.Graphics = FOTGraphicsSettings::FromPreset(EOTQualityPreset::High);
                D.Graphics.ViewDistanceTiles = 4;
                D.Graphics.AntiAliasing = 2;
                const bool Saved = D.SaveGraphicsSettings();
                D.Graphics = FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
                const bool Loaded = D.LoadGraphicsSettings();
                D.GraphicsSaveRestoreOk = Saved && Loaded && D.Graphics.Preset == EOTQualityPreset::High && D.Graphics.ViewDistanceTiles == 4;
                // Reset back to Low for Intel Mac default
                D.Graphics = FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
                D.SaveGraphicsSettings();
                D.World.ApplyQuality(D.Graphics);
            } else if (D.TestTicks >= FramesPerSet+27) {
                D.FinishTestAndExit(FullWeather?TEXT("weather20_report.json"):TEXT("weather12_report.json"));
                return;
            }
            D.World.ShortTurn=D.Run->curtailed();
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
            return;
        }

        if (D.TestMode == TEXT("slice")) {
            const auto& PrevSnap = D.Run->state().currentSnapshot();
            const size_t PrevCars = PrevSnap.carCount;
            if (D.TestTicks == 15) {
                RequestShot(TEXT("01_kurihama_start.png"));
            }
            ot::sim::Command Cmd;
            if (PrevSnap.phase == ot::sim::RunPhase::Paused) {
                Cmd.pauseToggle = true;
            } else {
                Cmd = ComputeAutopilot(D.Run->state());
            }
            D.LastThrottle = static_cast<float>(Cmd.throttle);
            D.LastBrake = static_cast<float>(Cmd.brake);
            D.Run->advance(Elapsed, Cmd);

            const auto& Snap = D.Run->state().currentSnapshot();
            D.MaxPathRecorded = FMath::Max(D.MaxPathRecorded, Snap.pathM);
            ot::present::UpdateContext(D.MaxPathRecorded, D.LastGtMs, D.LastRtMs, D.LastGpuMs);

            if (Snap.callIndex > D.LastLoggedCallIndex) {
                D.LastLoggedCallIndex = Snap.callIndex;
                const auto& Call = D.Run->state().service().calls[Snap.callIndex];
                const double TargetM = D.Run->state().resolvedPath().cumulativeM[static_cast<size_t>(Call.vertex)];
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"stop\",\"callIndex\":%d,\"nodeId\":\"%s\",\"tick\":%llu,\"pathM\":%.4f,\"targetM\":%.4f,\"errM\":%.4f}"),
                    int(Snap.callIndex), *JsonEscape(U(Call.nodeId)), static_cast<unsigned long long>(Snap.tick),
                    Snap.pathM, TargetM, Snap.pathM - TargetM));
            }
            if (Snap.activeDoorCut && !D.DoorCutObserved) {
                D.DoorCutObserved = true;
                RequestShot(TEXT("02_taura_doorcut.png"));
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"door_cut_on\",\"tick\":%llu}"), static_cast<unsigned long long>(Snap.tick)));
            } else if (!Snap.activeDoorCut && D.DoorCutObserved && !D.DoorCutCleared) {
                D.DoorCutCleared = true;
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"door_cut_off\",\"tick\":%llu}"), static_cast<unsigned long long>(Snap.tick)));
            }
            if (Snap.joinPrompt && !D.JoinPromptObserved) {
                D.JoinPromptObserved = true;
                RequestShot(TEXT("03_zushi_joining.png"));
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"join_prompt\",\"tick\":%llu}"), static_cast<unsigned long long>(Snap.tick)));
            }
            if (PrevCars == 11 && Snap.carCount == 15) {
                D.JoinSucceeded = true;
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"join_success\",\"tick\":%llu,\"cars\":%d}"),
                    static_cast<unsigned long long>(Snap.tick), int(Snap.carCount)));
            }
            D.World.ShortTurn=D.Run->curtailed();
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);

            if (Snap.phase == ot::sim::RunPhase::Completed || Snap.phase == ot::sim::RunPhase::Failed) {
                RequestShot(TEXT("04_zushi_completed.png"));
                D.SaveOk = D.FileAction(true, false);
                D.LoadOk = D.FileAction(false, false);
                D.ReplayOk = D.FileAction(false, true);
                D.FinishTestAndExit(TEXT("slice_report.json"));
                return;
            }
            return;
        }

        if (D.TestMode==TEXT("bench12") || D.TestMode == TEXT("bench6") || D.TestMode==TEXT("benchshort")) {
            const bool bCaptureShots = FParse::Param(FCommandLine::Get(), TEXT("OTBenchShots"));
            // -OTStartM= reaches a chosen place first. The warm-up counts from there.
            float StartAtM=0.f;
            if (!D.WarmupDone && FParse::Value(FCommandLine::Get(),TEXT("OTStartM="),StartAtM) &&
                D.Run->state().currentSnapshot().pathM<StartAtM) {
                for (int I=0;I<2400 && D.Run->state().currentSnapshot().pathM<StartAtM && FPlatformTime::Seconds()-Now<.1;++I)
                    D.Run->advance(ot::sim::kFixedDt,ComputeAutopilot(D.Run->state()));
                D.TestStartSec=Now;
            }
            const double ElapsedSinceStart = Now - D.TestStartSec;
            if (!D.WarmupDone) {
                D.WarmupPeakGtMs = FMath::Max(D.WarmupPeakGtMs, D.LastGtMs);
                D.WarmupPeakRtMs = FMath::Max(D.WarmupPeakRtMs, D.LastRtMs);
                D.WarmupPeakGpuMs = FMath::Max(D.WarmupPeakGpuMs, D.LastGpuMs);
                if (ElapsedSinceStart >= D.WarmupSec) {
                    D.WarmupDone = true;
                    D.MaxPathRecorded = 0.0;
                    D.Frames.Begin(D.World.TileSwapCount());
                    D.TestCaptureArmed = ot::present::StartCapture();
                    ot::present::UpdateContext(0.0, D.LastGtMs, D.LastRtMs, D.LastGpuMs);
                    if (bCaptureShots) RequestShot(TEXT("01_kurihama.png"));
                }
                D.World.ShortTurn=D.Run->curtailed();
                D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
                return;
            }

            const auto& BeforeSnap = D.Run->state().currentSnapshot();
            ot::sim::Command Cmd;
            if (BeforeSnap.phase == ot::sim::RunPhase::Paused) {
                // Record timing fault event honestly and resume so benchmark never hangs indefinitely.
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"timing_fault_resume\",\"tick\":%llu,\"pathM\":%.2f}"),
                    static_cast<unsigned long long>(BeforeSnap.tick), BeforeSnap.pathM));
                Cmd.pauseToggle = true;
            } else {
                Cmd = ComputeAutopilot(D.Run->state());
            }
            D.LastThrottle = static_cast<float>(Cmd.throttle);
            D.LastBrake = static_cast<float>(Cmd.brake);
            D.Run->advance(Elapsed, Cmd);

            const auto& Snap = D.Run->state().currentSnapshot();
            D.MaxPathRecorded = FMath::Max(D.MaxPathRecorded, Snap.pathM);
            ot::present::UpdateContext(D.MaxPathRecorded, D.LastGtMs, D.LastRtMs, D.LastGpuMs);

            if (Snap.callIndex > D.LastLoggedCallIndex) {
                D.LastLoggedCallIndex = Snap.callIndex;
                const auto& Call = D.Run->state().service().calls[Snap.callIndex];
                const double TargetM = D.Run->state().resolvedPath().cumulativeM[static_cast<size_t>(Call.vertex)];
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"stop\",\"callIndex\":%d,\"nodeId\":\"%s\",\"tick\":%llu,\"pathM\":%.4f,\"targetM\":%.4f}"),
                    int(Snap.callIndex), *JsonEscape(U(Call.nodeId)), static_cast<unsigned long long>(Snap.tick),
                    Snap.pathM, TargetM));
                if (bCaptureShots) {
                    if (Call.nodeId=="taura")RequestShot(TEXT("02_taura.png"));
                    if (Call.nodeId=="zushi")RequestShot(TEXT("03_zushi.png"));
                    if (Call.nodeId=="yokohama")RequestShot(TEXT("04_yokohama.png"));
                    if (Call.nodeId=="tokyo")RequestShot(TEXT("05_tokyo.png"));
                    if (Call.nodeId=="chiba")RequestShot(TEXT("06_chiba.png"));
                }
            }
            D.World.ShortTurn=D.Run->curtailed();
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);

            D.RecordFrame(ElapsedSinceStart,Snap.pathM);
            if (D.TestMode==TEXT("benchshort") && ElapsedSinceStart>=D.WarmupSec+D.MeasureSec) {
                D.FinishTestAndExit(TEXT("benchshort_report.json"));
                return;
            }
            if (D.TestMode==TEXT("bench12") &&
                (D.Run->state().service().calls.at(Snap.callIndex).nodeId=="zushi" || Snap.phase==ot::sim::RunPhase::Failed)) {
                D.FinishTestAndExit(TEXT("bench12_report.json"));return;
            }
            // The all-stops revision changes call indices. Stop at the same Chiba vertex.
            if (D.Run->state().service().calls.at(Snap.callIndex).nodeId=="chiba" || Snap.phase == ot::sim::RunPhase::Failed) {
                D.FinishTestAndExit(TEXT("bench6_report.json"));
                return;
            }
            return;
        }
    }

    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Client = GetWorld()->GetGameViewport();
    if (!PC || !Client || !Client->Viewport) {
#if PLATFORM_MAC
        D.QualityBar.Hide();
#endif
        return;
    }
    const bool Scripted=D.TestMode==TEXT("uitour") || D.TestMode==TEXT("navlook") || D.TestMode==TEXT("unolink") || D.TestMode==TEXT("wheel") || D.TestMode==TEXT("playcheck") || D.TestMode==TEXT("rate") || D.TestMode==TEXT("handles") || D.TestMode==TEXT("menubench") || D.TestMode==TEXT("maptest") || D.TestMode==TEXT("front") || D.TestMode==TEXT("controls") || D.TestMode==TEXT("tokyo") || D.TestMode==TEXT("touchbar");
    const bool Focused=Client->Viewport->HasFocus();
#if PLATFORM_MAC
    // The in-menu benchmark owns its own cap and validity checks.
    D.WindowFocus(Focused || D.Benchmark.active());
#endif
    if (!Focused && !Scripted && !D.Benchmark.driving()) {
#if PLATFORM_MAC
        D.QualityBar.Hide();
#endif
        if (D.HasFocus) { PC->FlushPressedKeys();D.World.Audio.StockPreview(-1,0,false,true); }
        if (D.Pad) D.Pad->rest();
        if (D.Link.driving()) D.Link.pause();
        if (D.Link.active() && D.HasFocus)
            D.World.Audio.CouplingTick(D.Link,D.Generation,0.f,0.f,false,true);
        D.ReleaseControls();
        D.World.Audio.StopSpeech();
        D.HasFocus = false;
        D.Rate.reset();
        D.World.Cab.resetLook();
        D.LastThrottle = 0.f;
        D.LastBrake = 0.f;
        return;
    }
#if PLATFORM_MAC
    // A missed Cocoa activation notification may leave UE at its background gain.
    // Never change the macOS output level or override the player's U switch.
    if(Focused && D.TestMode.IsEmpty() && !D.World.Quiet && FApp::GetVolumeMultiplier()==0.f)
        FApp::SetVolumeMultiplier(1.f);
#endif
    D.HasFocus = true;
    D.PollPad(DeltaSeconds);
    D.World.Audio.Touch.Reset();
#if PLATFORM_MAC
    void* BarHost=nullptr;
    if (!GIsEditor && (D.TestMode.IsEmpty() || D.TestMode==TEXT("touchbar"))) {
        if (const auto Window=Client->GetWindow()) {
            if (const auto Native=Window->GetNativeWindow()) BarHost=Native->GetOSWindowHandle();
        }
    }
    const bool Driving=BarHost && D.Run && !D.Link.active() && !D.Home.active() && !D.SettingsOpen && !D.PauseOpen && D.Gallery<0;
    D.QualityBar.Sync(Driving?BarHost:nullptr,OTQualityIndex(D.Graphics.Preset));
#include "Drive/CheckTouchBar.inl"
#endif
    const bool PointMenu=(D.SettingsOpen?true:
        D.Home.active() || D.Link.active() || (D.Run && !D.PauseOpen && D.Incidents.choosing())) && !Scripted;
    if(PC->bShowMouseCursor!=PointMenu) {
        PC->bShowMouseCursor=PointMenu;
        if(PointMenu) {
            FInputModeGameAndUI MenuInput;
            MenuInput.SetHideCursorDuringCapture(false);
            MenuInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            PC->SetInputMode(MenuInput);
        } else PC->SetInputMode(FInputModeGameOnly());
    }
    // Our reader replaces the engine's gamepad keys while a pad is present.
    // macOS may publish a second, virtual pad for the same device.
    auto PadHas = [&D](const FKey& K) { return D.PadNow.connected && K.IsGamepadKey(); };
    auto Press = [PC,&D,Scripted,PadHas](FKey K) {
        if(Scripted)return D.ScriptKey==K;
        if(!PadHas(K))return PC->WasInputKeyJustPressed(K);
        const int I=D.PadKey(K);
        return I>=0 && D.PadNow.down[I] && !D.PadWas.down[I];
    };
    auto Held = [PC,&D,PadHas](FKey K) {
        if(!D.TestMode.IsEmpty())return false;
        if(!PadHas(K))return PC->IsInputKeyDown(K);
        const int I=D.PadKey(K);
        return I>=0 && D.PadNow.down[I];
    };
    auto Analog = [PC,&D,PadHas](FKey K) { return PadHas(K)?D.PadAxis(K):PC->GetInputAnalogKeyState(K); };
    auto HornKey = [&]() { return Held(EKeys::SpaceBar) || Held(EKeys::Gamepad_FaceButton_Right) ||
        Press(EKeys::SpaceBar) || Press(EKeys::Gamepad_FaceButton_Right); };
    // The game switch never adjusts system output.
    if (Press(EKeys::U)) {
        D.World.Quiet=!D.World.Quiet;
        D.HornMuted=D.World.Quiet;
        if (D.World.Quiet) D.World.Audio.StopSpeech();
        D.Status=D.World.Quiet?TEXT("音声 オフ"):TEXT("音声 オン");
    }
    if (D.PauseOpen || D.SettingsOpen || D.Home.active() || Press(EKeys::O) ||
        Press(EKeys::Gamepad_Special_Left)) D.World.Audio.StopSpeech();
    if ((D.Home.active() && !D.Link.driving() && D.SoundRow<0) || D.PauseOpen || D.SettingsOpen || D.Gallery>=0 ||
        Press(EKeys::Enter) || Press(EKeys::O) || Press(EKeys::F1) ||
        Press(EKeys::Gamepad_Special_Right) || Press(EKeys::Gamepad_Special_Left) ||
        Press(EKeys::B) || Press(EKeys::F9) || Press(EKeys::F6) || Press(EKeys::Escape)) D.ReleaseControls();
    if (!HornKey() || D.HornMuted) D.World.Audio.SetHorn(false);
    auto WheelInput=[&]()->int {
        return ot::game::MasterController::wheelStep(D.WheelMode,Press(EKeys::MouseScrollUp),
            Press(EKeys::MouseScrollDown),Scripted?0.f:PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis));
    };
#include "Drive/DriveMenu.inl"
    if (Press(EKeys::B)) {
        D.Import();
        PC->FlushPressedKeys();
        D.LastTime = FPlatformTime::Seconds();
        return;
    }
    if (Press(EKeys::Tab)) D.Switch((D.Index + 1) % int(D.Home.services.size()));
    if (!D.Run) return;
    if (D.Gallery<0) D.World.Traffic.Inspect=-1;
    if (D.Gallery >= 0) {
        // Studio photographs hold the train still.
    } else if (Press(EKeys::F5) || Press(EKeys::F9) || Press(EKeys::F6)) {
        const bool Ok=D.FileAction(Press(EKeys::F5), Press(EKeys::F6), Held(EKeys::LeftShift) || Held(EKeys::RightShift));
        if (D.TestMode==TEXT("maptest")) {
            if (Press(EKeys::F5))D.SaveOk=Ok;
            if (Press(EKeys::F9))D.LoadOk=Ok;
        }
        D.LastTime = FPlatformTime::Seconds();
    } else {
        using namespace ot::sim;
        if (Press(EKeys::V) || Press(EKeys::Gamepad_FaceButton_Top)) {
            D.View = (D.View + 1) % (D.World.Fleet.HasUpper()?5:3);
            D.World.Cab.resetLook();
        }
        const bool C = Press(EKeys::C), R3 = Press(EKeys::Gamepad_RightThumbstick);
        if (D.View != 0 && (C || R3)) {
            D.View = 0;
            D.World.Cab.resetLook();
        } else if (D.View == 0) {
            D.World.Cab.update(C, R3, Analog(EKeys::Gamepad_RightX),
                               Analog(EKeys::Gamepad_RightY), DeltaSeconds);
        }
        if (Press(EKeys::R) || (D.Run->state().currentSnapshot().phase==RunPhase::Failed && Press(EKeys::Gamepad_FaceButton_Bottom))) {
            if(D.Run->state().currentSnapshot().failReason.rfind("overshoot:",0)==0){
                if(D.Run->correctOvershoot()){D.ReleaseControls();D.Rate.reset();}
                return;
            }
            D.Run->retry();D.Rate.reset();D.Timing.build(D.Guide,D.Run->state().resolvedPath(),D.Run->state().service());
        }
        if (!D.Run->state().currentSnapshot().joinPrompt &&
            (Press(EKeys::D) || Press(EKeys::Gamepad_FaceButton_Left))) {
            D.Handle.release();
            D.Run->setAutomatic(!D.Run->automatic());
            D.Status=D.Run->replaying()?TEXT("リプレイ中"):TEXT("");
        }
        const auto& S = D.Run->state().currentSnapshot();
        if (Press(EKeys::A) && !D.Incidents.active()) {
            if (S.mode == SignalMode::Normal) D.Run->signal(SignalMode::Atc, S.limitMps);
            else D.Run->signal(SignalMode::Normal, std::nullopt);
        }
        Command Input;
        // Pause is consumed by DriveMenu before simulation input.
        auto Trigger = [&Analog,Scripted](FKey Key) {
            if (Scripted) return 0.f;
            return FMath::Clamp((Analog(Key) - .08f)/.92f, 0.f, 1.f);
        };
        const bool Live=!D.Run->replaying() && !S.detachBlackout && S.phase!=RunPhase::Paused &&
                        S.phase!=RunPhase::Failed && S.phase!=RunPhase::Completed;
        const bool Joining=S.phase==RunPhase::Joining && S.joinPrompt.has_value();
        const bool Choosing=Live && D.Incidents.choosing();
        if (Choosing) {
            if(Press(EKeys::Up) || Press(EKeys::Gamepad_DPad_Up))D.Incidents.move(-1);
            if(Press(EKeys::Down) || Press(EKeys::Gamepad_DPad_Down))D.Incidents.move(1);
            bool Take=Press(EKeys::Enter) || Press(EKeys::Gamepad_FaceButton_Bottom);
            if(!Scripted && FSlateApplication::IsInitialized()){
                const bool Holding=PC->IsInputKeyDown(EKeys::LeftMouseButton) ||
                    FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
                float PX=0,PY=0;
                if(Holding && !D.MenuButtonDown && FOTDrive::Pointer(Client,PX,PY)){
                    using Sheet=ot::incident::Panel;
                    const FIntPoint Pixels=Client->Viewport->GetSizeXY();
                    const float Unit=FMath::Max(.4f,FMath::Min(Pixels.X/1280.f,Pixels.Y/720.f));
                    const int Row=ot::incident::touch(PX/Unit-(Pixels.X/Unit-Sheet::Wide)*.5f,PY/Unit-Sheet::Top,int(D.Incidents.options().size()));
                    if(Row>=0){D.Incidents.cursor=Row;Take=true;}
                }
                D.MenuButtonDown=Holding;
            }
            if(Take && D.Incidents.decide(*D.Run,D.Incidents.cursor) && D.Run->curtailed())
                D.Timing.build(D.Guide,D.Run->state().resolvedPath(),D.Run->state().service());
            D.ReleaseControls();
            if(!D.Run->automatic())Input.brake=.5;
        } else if (Live) {
            const int Shift=D.PadNow.digitalTriggers?D.PadNotch.step(D.PadNow.r2>.5f,D.PadNow.l2>.5f,DeltaSeconds):0;
            const bool ArrowUp=Press(EKeys::Up) || Press(EKeys::Gamepad_DPad_Up) || Shift>0;
            const bool ArrowDown=Press(EKeys::Down) || Press(EKeys::Gamepad_DPad_Down) || Shift<0;
            const bool FailedJoin=Joining && D.Run->coupling().failed();
            Input.retryJoin=FailedJoin && ArrowUp && !ArrowDown;
            const int Scroll=FailedJoin || D.Run->automatic() || D.ShowHelp?0:WheelInput();
            const auto Action=D.Handle.detents(ArrowUp && (!FailedJoin || Input.retryJoin),ArrowDown && !FailedJoin,Scroll,Joining,
                Held(EKeys::W)?1.:Trigger(EKeys::Gamepad_RightTriggerAxis),
                Held(EKeys::S)?1.:Trigger(EKeys::Gamepad_LeftTriggerAxis));
            Input.throttle=Action.power;
            Input.brake=Action.brake;
            if (ArrowUp && ArrowDown) D.Run->setAutomatic(false);
            // The horn is a deliberate local sound, independent of traction
            // ambience at startup. Explicit mute, focus and menus take priority.
            D.World.Audio.SetHorn(!D.HornMuted && HornKey());
        } else D.ReleaseControls();
        D.LimitBrake=Live && D.CurrentLimits && !D.Run->automatic() &&
            ot::game::restrictionBrake(S);
        if(D.LimitBrake) {
            Input.throttle=0.;
            Input.brake=std::max(Input.brake,.85);
        }
        if(Live && !D.Run->automatic() && D.Incidents.overdue(S.tick)) {
            Input.throttle=0.;
            Input.brake=std::max(Input.brake,.85);
        }
        const bool Check=D.TestMode==TEXT("controls") || D.TestMode==TEXT("handles");
        const double BeforePassM=S.pathM;
        const auto BeforePassTick=S.tick;
        // Visual fixtures only. PNG readback may occupy a full frame on
        // Intel Metal. Step the shot sequence by ten normal 60 Hz ticks.
        // The live cab, real-time playcheck and host guard retain wall time.
        const bool CabPictures=(D.TestMode==TEXT("maptest") && FParse::Param(FCommandLine::Get(),TEXT("OTChooser"))) ||
            (D.TestMode==TEXT("playcheck") &&
            FParse::Param(FCommandLine::Get(),TEXT("OTManualFrame")) &&
            FParse::Param(FCommandLine::Get(),TEXT("OTPlayPhotos")));
        const double DriveSeconds=Check?(Joining?4.:1.)/60.:D.TestMode==TEXT("rate")?1./30.:
            CabPictures && CabSeconds>0.?10./60.:CabSeconds;
        if(!Check && (Press(EKeys::K) || Press(EKeys::Gamepad_DPad_Right)) && !D.Link.active() && ot::game::WaitSkip::offered(*D.Run))
            D.Skip.start(*D.Run);
        if(D.Incidents.choosing() && D.Rate.factor>1)D.Rate.reset();
        if(D.Skip.on && !D.Incidents.choosing())D.Skip.advance(*D.Run);
        else D.Rate.advance(*D.Run,DriveSeconds,Input,Joining);
        D.Incidents.update(*D.Run);
        D.ListenIn();
        D.SkyWatch();
        if(D.Run->state().currentSnapshot().phase==RunPhase::Completed && !D.Incidents.change().empty() && !D.Run->replaying()){
            // Time to read the marks of the first train.
            if(D.ChangeSince<=0.)D.ChangeSince=FPlatformTime::Seconds();
            else if(FPlatformTime::Seconds()-D.ChangeSince>7.){D.ChangeSince=0.;D.ContinueBeyond();}
        } else D.ChangeSince=0.;
        const auto& AfterPass=D.Run->state().currentSnapshot();
        D.Timing.observe(BeforePassM,BeforePassTick,AfterPass.pathM,AfterPass.tick);
        if (Joining!=(S.phase==RunPhase::Joining) || (Joining && D.Run->coupling().failed()))
            D.Handle.release();
        if (Check && (D.ScriptKey!=EKeys::Invalid || D.TestTicks<=12)) {
            D.EventLogJson.Add(FString::Printf(
                TEXT("{\"event\":\"control\",\"frame\":%d,\"step\":%d,\"key\":\"%s\",\"join\":%d,\"retry\":%d,\"horn\":%d}"),
                D.TestTicks,D.Handle.notch,*D.ScriptKey.ToString(),int(Input.joinInput),int(Input.retryJoin),int(D.World.Audio.HornRequested())));
        }
        D.LastThrottle=static_cast<float>(D.Run->controls().throttle);
        D.LastBrake=static_cast<float>(D.Run->controls().brake);
        const auto Phase=D.Run->state().currentSnapshot().phase;
        if (Phase==RunPhase::Paused || Phase==RunPhase::Failed || Phase==RunPhase::Completed) D.ReleaseControls();
        if (Phase==RunPhase::Paused) {
            // A timing fault freezes the existing run until the player resumes it.
            D.PauseOpen=true;
            D.PauseRow=0;
            D.HudPref.open();
        }
    }
    if(D.Gallery<0 && !D.Home.active() && !D.PauseOpen && !D.SettingsOpen) {
        const auto& Moment=D.Run->state().currentSnapshot();
        const auto Source=ot::game::LimitSource::read(Moment,D.Run->state().service().id);
        const auto Shown=ot::sim::buildHudDisplay(Moment,D.Run->state().service(),D.Run->state().resolvedPath(),D.Run->state().nodeNames());
        // With the driver's calls on, one voice in the cab says everything.
        const char Who=D.Pointing?'D':D.AnnouncementMode==2?'M':'F';
        const auto Words=D.LimitVoice.step(D.Generation,Moment,Source,Shown.showPreview && Shown.previewLimitKmh?*Shown.previewLimitKmh:-1,Who);
        if(D.ReadLimit && !D.World.Quiet && !Words.empty())D.World.Audio.ReadLimit(Words);
        const auto Calls=D.PointVoice.step(D.Generation,Moment,D.Run->state().service(),D.Run->state().resolvedPath(),
            ot::game::LimitSource::cabSignal(D.Run->state().service().id,Moment.displayPathM));
        if(D.Pointing && !D.World.Quiet && !Calls.empty())D.World.Audio.ReadLimit(Calls,true);
    }
    {
        const auto& Moment=D.Run->state().currentSnapshot();
        const double Clock=double(Moment.tick)/60.;
        const auto* Cue=D.Talk.cue(Clock);
        D.World.Audio.RadioTick(D.Talk.clips(),Cue?Cue->clip:std::string(),Cue?Cue->number:0,D.Talk.talking(Clock),
            D.PauseOpen || D.SettingsOpen || Moment.phase==ot::sim::RunPhase::Paused,
            D.World.Quiet || !D.RadioTalk || D.Home.active() || D.Gallery>=0);
    }
    D.World.Audio.LimitTick(D.World.Quiet || (!D.ReadLimit && !D.Pointing) || D.PauseOpen || D.SettingsOpen || D.Home.active());
    D.World.ShortTurn=D.Run->curtailed();
    D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
    if(D.Gallery<0 && D.TestMode.IsEmpty() && D.World.Traffic.Inspect<0) {
        const auto& Passed=D.World.Traffic.Current;
        D.World.Seen.pass(Passed.family,Passed.distance);
    }
}

void AOTDriveHUD::DrawHUD() {
    Super::DrawHUD();
    auto* Mode = GetWorld()->GetAuthGameMode<AOTDriveMode>();
    if (!Mode || !Mode->Drive || !Canvas) return;
    const auto& D = *Mode->Drive;
    const FLinearColor Paper(.93f, .97f, 1), Blue(.18f, .67f, 1), Gold(1, .71f, .19f),
        Red(.92f, .28f, .24f), Ink(.008f, .021f, .045f, .91f);
    const float W = Canvas->SizeX, H = Canvas->SizeY;
#include "Drive/DrawDriveHud.inl"
}
