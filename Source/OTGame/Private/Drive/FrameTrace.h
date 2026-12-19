#pragma once
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

// Render-frame values and drawable presentation times are separate clocks.
// Append fixed-size rows in memory, with neither disk I/O nor text formatting
// in the measured loop. Resource samples in health.jsonl include monotonic
// host time for cross-checks at the guard's one-second cadence.
struct FOTFrameTrace {
    struct FSample {
        double Seconds, PathM;
        float FrameMs,GameMs,RenderMs,GpuMs,PrivateMiB,CellMs;
        int32 Draws,Tris,Cell,Swaps,Opposing;
        int32 InnerX,InnerY,OutputX,OutputY,Thermal;
        float PlacementMs,SubmissionMs,AsyncReadyMs,GCMs;
        int32 Channels,AssetWaits,RecordGC;
    };
    TArray<FSample> Rows;
    int32 Omitted=0;
    int32 PreviousSwaps=0;
    void Begin(int32 Swaps) {
        Rows.Reset(); Omitted=0;
        Rows.Reserve(24000);
        PreviousSwaps=Swaps;
    }
    void Add(FSample Value) {
        if (Rows.Num()>=360000) {++Omitted;return;}
        if (Value.Swaps==PreviousSwaps)Value.CellMs=0;
        PreviousSwaps=Value.Swaps;
        Rows.Add(Value);
    }
    bool Write(const FString& Folder) {
        if (!Rows.Num())return false;
        const FString Path=FPaths::Combine(Folder,TEXT("render_frames.csv"));
        TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*Path));
        if (!Writer)return false;
        auto WriteLine=[&](const FString& Line) {
            FTCHARToUTF8 Str(*Line);
            Writer->Serialize(const_cast<ANSICHAR*>(Str.Get()),Str.Length());
        };
        WriteLine(TEXT("elapsed_s,path_m,frame_ms,gt_ms,rt_ms,gpu_ms,physical_mib,draw_calls,triangles,cell,swaps,last_swap_ms,opposing,internal_x,internal_y,output_x,output_y,thermal,placement_ms,submit_ms,async_ready_ms,gc_ms,channels,traffic_late,gc_count\n"));
        for (const auto& A:Rows) {
            WriteLine(FString::Printf(TEXT("%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.3f,%d,%d,%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%d,%d,%d\n"),
                A.Seconds,A.PathM,A.FrameMs,A.GameMs,A.RenderMs,A.GpuMs,A.PrivateMiB,A.Draws,A.Tris,A.Cell,A.Swaps,A.CellMs,A.Opposing,
                A.InnerX,A.InnerY,A.OutputX,A.OutputY,A.Thermal,A.PlacementMs,A.SubmissionMs,A.AsyncReadyMs,A.GCMs,
                A.Channels,A.AssetWaits,A.RecordGC));
        }
        const bool Ok=Writer->Close() && !Writer->IsError();
        Rows.Empty();
        return Ok;
    }
};
