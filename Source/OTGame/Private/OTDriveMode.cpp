#include "OTDriveMode.h"
#include "Drive/OTWorld.h"
#include "Drive/PresentTracker.h"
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
#include "DynamicRHI.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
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
    uint64 Generation = 0;
    int Index = 0, View = 0, Gallery = -1;
    float Angle = -.75f, Radius = 1730;
    FString Status;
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
    bool SettingsOpen = false;
    int32 SettingsRow = 0;
    bool GraphicsSaveRestoreOk = false;
    int32 LastDrawCalls = 0;
    int32 LastPrimitives = 0;
    uint64 PeakPhysicalBytes = 0;

    FString GraphicsPath() const {
        return FPaths::Combine(TestMode.IsEmpty() ? FPaths::ProjectSavedDir() : TestOutDir, TEXT("OTGraphicsSettings.txt"));
    }

    bool SaveGraphicsSettings() const {
        const FString Body = FString::Printf(
            TEXT("preset=%d\nview_tiles=%d\nshadows=%d\naa=%d\ntexture=%d\nscreen_pct=%d\nrain=%d\nfoliage=%d\nvsync=%d\nmax_fps=%d\n"),
            int(Graphics.Preset), Graphics.ViewDistanceTiles, Graphics.Shadows ? 1 : 0,
            Graphics.AntiAliasing, Graphics.TextureQuality, Graphics.ScreenPercentage,
            Graphics.RainDrops ? 1 : 0, Graphics.Foliage ? 1 : 0, Graphics.VSync ? 1 : 0, Graphics.MaxFps);
        return FFileHelper::SaveStringToFile(Body, *GraphicsPath());
    }

    bool LoadGraphicsSettings() {
        FString Body;
        if (!FFileHelper::LoadFileToString(Body, *GraphicsPath())) return false;
        TArray<FString> Lines;
        Body.ParseIntoArrayLines(Lines);
        for (const FString& Line : Lines) {
            FString K, V;
            if (!Line.Split(TEXT("="), &K, &V)) continue;
            const int32 Val = FCString::Atoi(*V);
            if (K == TEXT("preset")) Graphics.Preset = static_cast<EOTQualityPreset>(FMath::Clamp(Val, 0, 3));
            else if (K == TEXT("view_tiles")) Graphics.ViewDistanceTiles = FMath::Clamp(Val, 2, 4);
            else if (K == TEXT("shadows")) Graphics.Shadows = (Val != 0);
            else if (K == TEXT("aa")) Graphics.AntiAliasing = FMath::Clamp(Val, 0, 2);
            else if (K == TEXT("texture")) Graphics.TextureQuality = FMath::Clamp(Val, 0, 3);
            else if (K == TEXT("screen_pct")) Graphics.ScreenPercentage = FMath::Clamp(Val, 50, 100);
            else if (K == TEXT("rain")) Graphics.RainDrops = (Val != 0);
            else if (K == TEXT("foliage")) Graphics.Foliage = (Val != 0);
            else if (K == TEXT("vsync")) Graphics.VSync = (Val != 0);
            else if (K == TEXT("max_fps")) Graphics.MaxFps = FMath::Clamp(Val, 0, 240);
        }
        return true;
    }

    // Isolated automated verification harness (disabled unless -OTDriveTest= is passed)
    FString TestMode;
    FString TestOutDir;
    FString BveTestDir;
    bool TestCaptureArmed = false;
    bool TestFinished = false;
    int32 TestTicks = 0;
    double TestStartSec = 0.0;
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

    bool Switch(int Next) {
        using namespace ot::data;
        TArray<uint8> File;
        const TCHAR* Name = Next ? TEXT("Data/Routes/yokosuka_sobu_network.json") : TEXT("Data/Slice/kurihama_zushi_slice.json");
        Status = TEXT("路線を読み込めません");
        if (!FFileHelper::LoadFileToArray(File, *FPaths::Combine(FPaths::ProjectDir(), Name))) return false;
        auto Pack = std::make_shared<ScenarioBundle>();
        std::vector<Diagnostic> Errors;
        const auto Json = Bytes(File);
        if (!loadScenarioBundleFromJson(Json, *Pack, Errors) || !validateScenarioBundle(*Pack).ok) return false;
        const size_t Slot = Next ? Next - 1 : 0;
        if (Slot >= Pack->services.size()) return false;
        auto Candidate = ot::game::RunSession::start(Pack, sha256Hex(Json), Pack->services[Slot].id,
            TCHAR_TO_UTF8(*FGuid::NewGuid().ToString(EGuidFormats::Digits).ToLower()));
        if (!Candidate) return false;
        Run.swap(Candidate);
        ++Generation;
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
        Run.swap(Candidate);
        ++Generation;
        Index = -1;
        Gallery = -1;
        Status = TEXT("BVE  仮の性能曲線・時刻・形状");
#else
        Status = TEXT("BVE 無効");
#endif
    }

    bool FileAction(bool Save, bool Play) {
        if (!Run) return false;
        const auto& Id = Run->state().service().id;
        const auto Folder = FPaths::Combine(TestMode.IsEmpty() ? FPaths::ProjectSavedDir() : TestOutDir, TEXT("SaveGames"));
        const auto Path = FPaths::Combine(Folder, U(Id) + TEXT(".otrun"));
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
        auto Candidate = ot::game::RunSession::open(Run->pack(), Run->hash(), Id, Bytes(File), Play);
        if (!Candidate) return false;
        Run.swap(Candidate);
        ++Generation;
        Status = Play ? TEXT("リプレイ") : TEXT("再開しました");
        return true;
    }

    void FinishTestAndExit(const FString& ReportFilename) {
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
        const FPresentSummary Summary = WritePresentsCsv(TestOutDir, Presents);
        const double ElapsedWall = FPlatformTime::Seconds() - TestStartSec;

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
        FGenericPlatformMisc::RequestExit(false);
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
    FParse::Value(FCommandLine::Get(), TEXT("OTDriveTest="), Drive->TestMode);
    if (Drive->TestMode.IsEmpty() && Drive->LoadGraphicsSettings()) {
        Drive->World.ApplyQuality(Drive->Graphics);
    }
    Drive->World.ApplyEnvironment(Drive->TimeOfDay, Drive->Weather);
    Camera = GetWorld()->SpawnActor<ACameraActor>();
    if (auto* PC = GetWorld()->GetFirstPlayerController()) {
        PC->bAutoManageActiveCameraTarget = false;
        PC->SetViewTarget(Camera);
    }
    Drive->LastTime = FPlatformTime::Seconds();

    // Test files never replace a player save or graphics profile.
    if (!Drive->TestMode.IsEmpty()) {
        if (!FParse::Value(FCommandLine::Get(), TEXT("OTDriveOut="), Drive->TestOutDir) || Drive->TestOutDir.IsEmpty()) {
            Drive->TestOutDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("DriveTest"));
        }
        IFileManager::Get().MakeDirectory(*Drive->TestOutDir, true);
        FParse::Value(FCommandLine::Get(), TEXT("OTBveTestDir="), Drive->BveTestDir);
        float ParsedWarmup = 60.0f;
        if (FParse::Value(FCommandLine::Get(), TEXT("OTWarmupSec="), ParsedWarmup)) {
            Drive->WarmupSec = FMath::Max(0.0, static_cast<double>(ParsedWarmup));
        }
        Drive->TestStartSec = FPlatformTime::Seconds();
        if (Drive->TestMode == TEXT("bench6")) {
            Drive->Switch(1); // svc_narita_airport_e217
            Drive->ShowTelemetry = true;
        } else {
            Drive->Switch(0); // g1_local_113_mix
            Drive->TestCaptureArmed = ot::present::StartCapture();
        }
    }
}

void AOTDriveMode::EndPlay(const EEndPlayReason::Type Reason) {
    if (Drive) {
        if (Drive->TestCaptureArmed) {
            ot::present::CaptureStats Ignored;
            ot::present::StopAndDrain(Ignored);
            Drive->TestCaptureArmed = false;
        }
        Drive->World.Close();
    }
    Drive.Reset();
    Super::EndPlay(Reason);
}

void AOTDriveMode::Tick(float DeltaSeconds) {
    Super::Tick(DeltaSeconds);
    if (!Drive) return;
    auto& D = *Drive;
    const double Now = FPlatformTime::Seconds();
    const double Elapsed = Now - D.LastTime;
    D.LastTime = Now;

    D.LastGtMs = FPlatformTime::ToMilliseconds(GGameThreadTime);
    D.LastRtMs = FPlatformTime::ToMilliseconds(GRenderThreadTime);
    D.LastGpuMs = GDynamicRHI ? FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()) : 0.0;
    D.LastDrawCalls = GNumDrawCallsRHI[0];
    D.LastPrimitives = GNumPrimitivesDrawnRHI[0];
    D.PeakPhysicalBytes = FMath::Max<uint64>(D.PeakPhysicalBytes, FPlatformMemory::GetStats().UsedPhysical);

    if (!D.TestMode.IsEmpty()) {
        if (D.TestFinished || !D.Run) return;
        ++D.TestTicks;

        auto RequestShot = [&](const TCHAR* Filename) {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(D.TestOutDir, Filename), false, false);
        };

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
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
            return;
        }

        if (D.TestMode == TEXT("weather12")) {
            ot::present::UpdateContext(D.Run->state().currentSnapshot().pathM, D.LastGtMs, D.LastRtMs, D.LastGpuMs);
            static const TCHAR* kTimeNames[] = {TEXT("morning"), TEXT("day"), TEXT("evening"), TEXT("night")};
            static const TCHAR* kWeatherNames[] = {TEXT("clear"), TEXT("cloudy"), TEXT("rain")};
            const int32 Slot = (D.TestTicks - 10) / 14;
            const int32 Phase = (D.TestTicks - 10) % 14;
            if (D.TestTicks >= 10 && Slot >= 0 && Slot < 12) {
                const int32 Ti = Slot / 3;
                const int32 Wi = Slot % 3;
                if (Phase == 0) {
                    D.TimeOfDay = static_cast<EOTTimeOfDay>(Ti);
                    D.Weather = static_cast<EOTWeather>(Wi);
                    D.World.ApplyEnvironment(D.TimeOfDay, D.Weather);
                } else if (Phase == 8) {
                    const FString Name = FString::Printf(TEXT("cond_%02d_%s_%s.png"), Slot + 1, kTimeNames[Ti], kWeatherNames[Wi]);
                    RequestShot(*Name);
                }
            } else if (D.TestTicks == 185) {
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
            } else if (D.TestTicks >= 195) {
                D.FinishTestAndExit(TEXT("weather12_report.json"));
                return;
            }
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

        if (D.TestMode == TEXT("bench6")) {
            const bool bCaptureShots = FParse::Param(FCommandLine::Get(), TEXT("OTBenchShots"));
            const double ElapsedSinceStart = Now - D.TestStartSec;
            if (!D.WarmupDone) {
                D.WarmupPeakGtMs = FMath::Max(D.WarmupPeakGtMs, D.LastGtMs);
                D.WarmupPeakRtMs = FMath::Max(D.WarmupPeakRtMs, D.LastRtMs);
                D.WarmupPeakGpuMs = FMath::Max(D.WarmupPeakGpuMs, D.LastGpuMs);
                if (ElapsedSinceStart >= D.WarmupSec) {
                    D.WarmupDone = true;
                    D.MaxPathRecorded = 0.0;
                    D.TestCaptureArmed = ot::present::StartCapture();
                    ot::present::UpdateContext(0.0, D.LastGtMs, D.LastRtMs, D.LastGpuMs);
                    if (bCaptureShots) RequestShot(TEXT("01_kurihama.png"));
                }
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
                const TCHAR* StationShots[] = {
                    TEXT("01_kurihama.png"), TEXT("02_taura.png"), TEXT("03_zushi.png"),
                    TEXT("04_yokohama.png"), TEXT("05_tokyo.png"), TEXT("06_chiba.png")
                };
                if (bCaptureShots && Snap.callIndex < 6) {
                    RequestShot(StationShots[Snap.callIndex]);
                }
            }
            D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);

            // Stop benchmark exactly when Chiba stop (callIndex == 5, 60,000 m) is established.
            if (Snap.callIndex >= 5 || Snap.phase == ot::sim::RunPhase::Failed) {
                D.FinishTestAndExit(TEXT("bench6_report.json"));
                return;
            }
            return;
        }
    }

    auto* PC = GetWorld()->GetFirstPlayerController();
    auto* Client = GetWorld()->GetGameViewport();
    if (!PC || !Client || !Client->Viewport) return;
    if (!Client->Viewport->HasFocus()) {
        if (D.HasFocus) PC->FlushPressedKeys();
        D.HasFocus = false;
        D.World.Cab.resetLook();
        D.LastThrottle = 0.f;
        D.LastBrake = 0.f;
        return;
    }
    D.HasFocus = true;
    auto Press = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
    auto Held = [PC](FKey K) { return PC->IsInputKeyDown(K); };
    if (Press(EKeys::Escape)) { FPlatformMisc::RequestExit(false); return; }
    if (Press(EKeys::F3)) D.ShowTelemetry = !D.ShowTelemetry;
    if (Press(EKeys::T)) {
        D.TimeOfDay = static_cast<EOTTimeOfDay>((int(D.TimeOfDay) + 1) % 4);
        D.World.ApplyEnvironment(D.TimeOfDay, D.Weather);
    }
    if (Press(EKeys::Y)) {
        D.Weather = static_cast<EOTWeather>((int(D.Weather) + 1) % 3);
        D.World.ApplyEnvironment(D.TimeOfDay, D.Weather);
    }
    if (Press(EKeys::O)) {
        D.SettingsOpen = !D.SettingsOpen;
        if (D.SettingsOpen) D.DraftGraphics = D.Graphics;
    }
    if (D.SettingsOpen) {
        if (Press(EKeys::Up)) D.SettingsRow = (D.SettingsRow + 9) % 10;
        if (Press(EKeys::Down)) D.SettingsRow = (D.SettingsRow + 1) % 10;
        const int Delta = Press(EKeys::Right) ? 1 : (Press(EKeys::Left) ? -1 : 0);
        if (Delta != 0) {
            auto& G = D.DraftGraphics;
            switch (D.SettingsRow) {
            case 0: G = FOTGraphicsSettings::FromPreset(static_cast<EOTQualityPreset>((int(G.Preset) + Delta + 4) % 4)); break;
            case 1: G.ViewDistanceTiles = FMath::Clamp(G.ViewDistanceTiles + Delta, 2, 4); break;
            case 2: G.Shadows = !G.Shadows; break;
            case 3: G.AntiAliasing = (G.AntiAliasing + Delta + 3) % 3; break;
            case 4: G.TextureQuality = FMath::Clamp(G.TextureQuality + Delta, 0, 3); break;
            case 5: G.ScreenPercentage = FMath::Clamp(G.ScreenPercentage + Delta * 10, 50, 100); break;
            case 6: G.RainDrops = !G.RainDrops; break;
            case 7: G.Foliage = !G.Foliage; break;
            case 8: G.VSync = !G.VSync; break;
            case 9: G.MaxFps = (G.MaxFps == 0) ? 30 : (G.MaxFps == 30 ? 60 : 0); break;
            }
        }
        if (Press(EKeys::Enter)) {
            D.Graphics = D.DraftGraphics;
            D.World.ApplyQuality(D.Graphics);
            D.SaveGraphicsSettings();
            D.SettingsOpen = false;
            D.Status = TEXT("画質設定を適用・保存しました");
        }
        if (Press(EKeys::BackSpace)) {
            D.DraftGraphics = FOTGraphicsSettings::FromPreset(EOTQualityPreset::Low);
        }
        D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
        return;
    }
    if (Press(EKeys::F4)) {
        D.Graphics = FOTGraphicsSettings::FromPreset(static_cast<EOTQualityPreset>((int(D.Graphics.Preset) + 1) % 4));
        D.World.ApplyQuality(D.Graphics);
        D.SaveGraphicsSettings();
    }
    if (Press(EKeys::B)) {
        D.Import();
        PC->FlushPressedKeys();
        D.LastTime = FPlatformTime::Seconds();
        return;
    }
    if (Press(EKeys::Tab)) D.Switch((D.Index + 1) % 8);
    if (!D.Run) return;
    if (!D.Run->state().currentSnapshot().detachBlackout && Press(EKeys::G)) D.Gallery = D.Gallery < 0 ? 0 : -1;
    if (D.Gallery >= 0) {
        if (Press(EKeys::Right)) D.Gallery = (D.Gallery + 1) % 3;
        if (Press(EKeys::Left)) D.Gallery = (D.Gallery + 2) % 3;
        float X = 0, Y = 0;
        PC->GetInputMouseDelta(X, Y);
        if (Held(EKeys::LeftMouseButton)) D.Angle += X * .012f;
        D.Radius = FMath::Clamp(D.Radius - 140.f * PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis), 1200.f, 3400.f);
    } else if (Press(EKeys::F5) || Press(EKeys::F9) || Press(EKeys::F6)) {
        D.FileAction(Press(EKeys::F5), Press(EKeys::F6));
        D.LastTime = FPlatformTime::Seconds();
    } else {
        using namespace ot::sim;
        if (Press(EKeys::V) || Press(EKeys::Gamepad_FaceButton_Top)) {
            D.View = (D.View + 1) % 3;
            D.World.Cab.resetLook();
        }
        const bool C = Press(EKeys::C), R3 = Press(EKeys::Gamepad_RightThumbstick);
        if (D.View != 0 && (C || R3)) {
            D.View = 0;
            D.World.Cab.resetLook();
        } else if (D.View == 0) {
            D.World.Cab.update(C, R3, PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX),
                               PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY), DeltaSeconds);
        }
        if (Press(EKeys::R)) D.Run->retry();
        const auto& S = D.Run->state().currentSnapshot();
        if (Press(EKeys::A)) {
            if (S.mode == SignalMode::Normal) D.Run->signal(SignalMode::Atc, S.limitMps);
            else D.Run->signal(SignalMode::Normal, std::nullopt);
        }
        Command Input;
        Input.pauseToggle = Press(EKeys::P);
        Input.joinInput = Press(EKeys::SpaceBar) || Press(EKeys::Gamepad_FaceButton_Bottom);
        Input.retryJoin = Press(EKeys::R) && S.phase == RunPhase::Joining;
        Input.brake = (Held(EKeys::S) || Held(EKeys::Down)) ? 1.0 : 0.0;
        auto Trigger = [PC](FKey Key) {
            return FMath::Clamp((PC->GetInputAnalogKeyState(Key) - .08f)/.92f, 0.f, 1.f);
        };
        if (Input.brake == 0.0) Input.brake = Trigger(EKeys::Gamepad_LeftTriggerAxis);
        Input.throttle = Input.brake > 0.0 ? 0.0 :
            ((Held(EKeys::W) || Held(EKeys::Up)) ? 1.0 : Trigger(EKeys::Gamepad_RightTriggerAxis));
        D.LastThrottle = static_cast<float>(Input.throttle);
        D.LastBrake = static_cast<float>(Input.brake);
        D.Run->advance(Elapsed, Input);
    }
    D.World.Update(Camera, D.Run->state(), D.Run->pack().get(), D.Generation, D.View, D.Gallery, D.Angle, D.Radius, D.LastThrottle, D.LastBrake);
}

void AOTDriveHUD::DrawHUD() {
    Super::DrawHUD();
    auto* Mode = GetWorld()->GetAuthGameMode<AOTDriveMode>();
    if (!Mode || !Mode->Drive || !Canvas) return;
    const auto& D = *Mode->Drive;
    const FLinearColor Paper(.93f, .97f, 1), Blue(.18f, .67f, 1), Gold(1, .71f, .19f),
        Red(.92f, .28f, .24f), Green(.25f, .82f, .44f), Ink(.008f, .021f, .045f, .91f);
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float Scale = FMath::Clamp(W / 900.f, .7f, 1.7f);
    auto Label = [&](const FString& T, float X, float Y, FLinearColor C, float Z = 1.f) {
        DrawText(T, C, X * Scale, Y * Scale, nullptr, Z * Scale);
    };
    DrawRect(Ink, 0, 0, W, 76 * Scale);
    if (!D.Run) { Label(D.Status, 18, 17, Gold); return; }
    const auto& Sim = D.Run->state();
    const auto& S = Sim.currentSnapshot();
    if (S.detachBlackout) {
        DrawRect(FLinearColor::Black, 0, 0, W, H);
        if (S.phase == ot::sim::RunPhase::Paused) Label(TEXT("一時停止    P で再開"), 18, 17, Paper);
        return;
    }
    const auto Hud = ot::sim::buildHudDisplay(S, Sim.service(), Sim.resolvedPath(), Sim.nodeNames());
    const auto& End = Sim.service().calls.back().nodeId;
    const auto EndName = Sim.nodeNames().find(End);
    const auto Destination = U(EndName == Sim.nodeNames().end() ? End : EndName->second);
    const bool Legacy = Sim.service().era.find("legacy") != std::string::npos;
    const TCHAR* Cabs[] = {TEXT("運転席"), TEXT("運転席・拡大"), TEXT("前方展望")};
    const TCHAR* Views[] = {Cabs[int(D.World.Cab.mode)], TEXT("車外"), TEXT("客室")};
    const TCHAR* Models[] = {TEXT("113系"), TEXT("E217系"), TEXT("E235系1000番台")};
    const TCHAR* Times[] = {TEXT("朝"), TEXT("昼"), TEXT("夕"), TEXT("夜")};
    const TCHAR* Weathers[] = {TEXT("晴"), TEXT("曇"), TEXT("雨")};
    const TCHAR* Presets[] = {TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Ultra")};
    if (D.Gallery >= 0) {
        Label(FString(TEXT("車両展示室   ")) + Models[D.Gallery], 18, 8, Paper, 1.6f);
        Label(TEXT("← →  車種    ドラッグ  回転    ホイール  拡縮    G  運転へ戻る"), 18, 45, Blue);
        return;
    }
    Label(FString::Printf(TEXT("%02d  %s 行   %d両   %s   %s/%s   [%s]   %s"), D.Index + 1, *Destination, int(S.carCount),
          Views[D.View], Times[int(D.TimeOfDay)], Weathers[int(D.Weather)], Presets[int(D.Graphics.Preset)],
          Legacy ? TEXT("非公式・架空運行（史料未照合）") : TEXT("非公式・架空運行")), 16, 8, Paper, 1.18f);
    Label(TEXT("C/R3 運転台  V 視点  G 展示  Tab 便  B 取込  T/Y 空  O 設定  A ATC  P 停止  F5/9/6 保存・復帰・再生  F3 計測  Esc 終了"), 16, 44, Blue, 0.92f);
    const float Y = H / Scale - 106;
    DrawRect(Ink, 0, Y * Scale, W, 106 * Scale);
    Label(FString::Printf(TEXT("%d km/h"), Hud.speedKmh), 16, Y + 10, Paper, 2.f);
    Label(Hud.nextStationName ? FString::Printf(TEXT("次は %s    %.0f m"), *U(*Hud.nextStationName), *Hud.remainingM) :
          TEXT("終着駅"), 210, Y + 13, Paper, 1.6f);
    auto Speed = [](std::optional<int32> V) { return V ? FString::FromInt(*V) : FString(TEXT("—")); };
    Label(TEXT("○ 制限  ") + Speed(Hud.limitKmh), 540, Y + 12, Paper, 1.3f);
    if (Hud.showAtcBadge) Label(TEXT("◆ 指示  ") + Speed(Hud.commandKmh), 688, Y + 12, Blue, 1.3f);
    if (Hud.showPreview) Label(FString::Printf(TEXT("予告  %d km/h    %.0f m"), *Hud.previewLimitKmh, *Hud.previewRemainingM), 540, Y + 49, Gold);
    Label(FString::Printf(TEXT("W/↑ 力行 %.0f%%   S/↓ 制動 %.0f%%"), D.LastThrottle * 100.f, D.LastBrake * 100.f), 16, Y + 51, Paper);
    // Synced lever bars
    DrawRect(FLinearColor(0.12f, 0.16f, 0.22f, 0.9f), 16 * Scale, (Y + 78) * Scale, 170 * Scale, 8 * Scale);
    if (D.LastThrottle > 0.01f) {
        DrawRect(Green, 16 * Scale, (Y + 78) * Scale, 170.f * D.LastThrottle * Scale, 8 * Scale);
    } else if (D.LastBrake > 0.01f) {
        DrawRect(Red, 16 * Scale, (Y + 78) * Scale, 170.f * D.LastBrake * Scale, 8 * Scale);
    }
    Label(D.Run->finished() ? TEXT("再生終了") : D.Status, 210, Y + 51, Blue);
    DrawRect(Blue, 0, H - 14 * Scale, W * Hud.legRatio, 4 * Scale);
    DrawRect(Gold, 0, H - 6 * Scale, W * Hud.routeRatio, 3 * Scale);

    if (D.ShowTelemetry) {
        DrawRect(Ink, W - 440 * Scale, 84 * Scale, 430 * Scale, 140 * Scale);
        Label(FString::Printf(TEXT("RHI: %s  [%s]"), GDynamicRHI ? GDynamicRHI->GetName() : TEXT("None"), BuildConfigName()),
              W / Scale - 430, 90, Blue, 0.90f);
        Label(FString::Printf(TEXT("GT %.2f ms  RT %.2f ms  GPU %.2f ms"), D.LastGtMs, D.LastRtMs, D.LastGpuMs),
              W / Scale - 430, 112, Paper, 0.90f);
        Label(FString::Printf(TEXT("Draw %s  Tris %s  RSS %.0f MiB"),
              D.LastDrawCalls > 0 ? *FString::FromInt(D.LastDrawCalls) : TEXT("N/A"),
              D.LastPrimitives > 0 ? *FString::FromInt(D.LastPrimitives) : TEXT("N/A"),
              static_cast<double>(D.PeakPhysicalBytes) / (1024.0 * 1024.0)),
              W / Scale - 430, 134, Paper, 0.90f);
        Label(FString::Printf(TEXT("Tile %d (%s)"), D.World.ActiveCell(), *D.World.ActiveTileAssetId()),
              W / Scale - 430, 156, Gold, 0.85f);
        Label(FString::Printf(TEXT("SwapMax %.2f ms  Path %.1f m  Presents %llu"),
              D.World.MaxTileSwapMs(), S.pathM, static_cast<unsigned long long>(ot::present::PresentedCount())),
              W / Scale - 430, 178, Gold, 0.86f);
    }

    if (D.SettingsOpen) {
        DrawRect(Ink, 24 * Scale, 92 * Scale, 430 * Scale, 286 * Scale);
        Label(TEXT("画質設定  ↑↓選択  ←→変更  Enter適用保存  BS初期化  O閉じる"), 34, 100, Gold, 0.92f);
        const auto& G = D.DraftGraphics;
        const TCHAR* AANames[] = {TEXT("Off"), TEXT("FXAA"), TEXT("TAA")};
        const FString Rows[10] = {
            FString::Printf(TEXT("プリセット: %s"), Presets[int(G.Preset)]),
            FString::Printf(TEXT("描画距離(先読タイル): %d (%.0f m)"), G.ViewDistanceTiles, G.ViewDistanceTiles * 500.f),
            FString::Printf(TEXT("動的影: %s"), G.Shadows ? TEXT("ON") : TEXT("OFF")),
            FString::Printf(TEXT("アンチエイリアス: %s"), AANames[FMath::Clamp(G.AntiAliasing, 0, 2)]),
            FString::Printf(TEXT("テクスチャ品質: %d"), G.TextureQuality),
            FString::Printf(TEXT("内部解像度: %d%%"), G.ScreenPercentage),
            FString::Printf(TEXT("雨粒表現: %s"), G.RainDrops ? TEXT("ON") : TEXT("OFF")),
            FString::Printf(TEXT("植生表示: %s"), G.Foliage ? TEXT("ON") : TEXT("OFF")),
            FString::Printf(TEXT("垂直同期(VSync): %s"), G.VSync ? TEXT("ON") : TEXT("OFF")),
            FString::Printf(TEXT("上限FPS: %s"), G.MaxFps == 0 ? TEXT("無制限") : *FString::FromInt(G.MaxFps))
        };
        for (int32 r = 0; r < 10; ++r) {
            Label((r == D.SettingsRow ? TEXT("▶ ") : TEXT("  ")) + Rows[r], 36, 128 + r * 24, r == D.SettingsRow ? Gold : Paper, 0.95f);
        }
    }

    FString Prompt;
    using ot::sim::RunPhase;
    if (S.phase == RunPhase::Paused) Prompt = TEXT("一時停止    P で再開");
    else if (S.phase == RunPhase::Failed) Prompt = TEXT("停止位置超過    R で再試行");
    else if (S.phase == RunPhase::Completed) Prompt = TEXT("運転終了");
    else if (S.joinPrompt) Prompt = FString::Printf(TEXT("%s連結   Space   %d / %d   R で再試行"),
        S.joinPrompt->lastAttemptFailed ? TEXT("再挑戦   ") : TEXT(""), int(S.tick - S.joinPrompt->startTick), int(S.joinPrompt->targetTick));
    else if (S.activeDoorCut) Prompt = TEXT("先頭車 ドアカット");
    else if (S.phase == RunPhase::Stopped) Prompt = TEXT("停車完了");
    if (!Prompt.IsEmpty()) {
        DrawRect(Ink, 12 * Scale, 92 * Scale, 450 * Scale, 45 * Scale);
        Label(Prompt, 22, 101, Gold, 1.4f);
    }
}
