#include "OTGameModule.h"
#include "Modules/ModuleManager.h"

#if PLATFORM_MAC && !WITH_EDITOR && IS_MONOLITHIC
#include "Async/TaskGraphInterfaces.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderResource.h"
#include "RHI.h"

namespace {
// UE 4.27 Mac: the normal Metal device tears down its resources during
// RHIExit(). NullRHI only flushes the command list there. Global render
// resources can otherwise first drop their RHI refs during C++ finalization,
// after the render thread, task graph and deferred-deletion queue are gone.
void ReleaseHeadlessResources()
{
	if (!GUsingNullRHI || !GIsRHIInitialized || GIsCriticalError ||
		!IsInGameThread() || !IsInRenderingThread())
	{
		return;
	}
	int32 Released = 0;
	FRenderResource::ForAllResources([&Released](FRenderResource* Resource) {
		// ReleaseResource also unregisters the resource. A later global
		// destructor sees an uninitialized resource and cannot release it twice.
		Resource->ReleaseResource();
		++Released;
	});
	FString Directory;
	if (FParse::Value(FCommandLine::Get(), TEXT("OTDriveOut="), Directory) && !Directory.IsEmpty())
	{
		int32 Remaining = 0;
		FRenderResource::ForAllResources([&Remaining](FRenderResource*) { ++Remaining; });
		const FString Stats = FString::Printf(
			TEXT("{\"nullrhi\":1,\"released\":%d,\"remaining\":%d}"), Released, Remaining);
		FFileHelper::SaveStringToFile(Stats, *FPaths::Combine(Directory, TEXT("headless_release.json")),
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}
}
#endif

void FOTGameModule::StartupModule()
{
}

void FOTGameModule::ShutdownModule()
{
#if PLATFORM_MAC && !WITH_EDITOR && IS_MONOLITHIC
	// In the monolithic game, task graph shutdown follows module shutdown
	// and StopRHIThread and precedes the last RHIExit flush. Do not affect
	// editor commandlets, Metal playback, or reloadable modules.
	if (GUsingNullRHI && FParse::Param(FCommandLine::Get(), TEXT("nullrhi")) &&
		FTaskGraphInterface::IsRunning() && IsEngineExitRequested())
	{
		TFunction<void()> OnShutdown(&ReleaseHeadlessResources);
		FTaskGraphInterface::Get().AddShutdownCallback(OnShutdown);
	}
#endif
}

IMPLEMENT_PRIMARY_GAME_MODULE(FOTGameModule, OTGame, "OpenTrainSimulator");
