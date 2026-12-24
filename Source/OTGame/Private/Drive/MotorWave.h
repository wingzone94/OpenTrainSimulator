#pragma once
#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "MotorSynth.h"
#include "MotorWave.generated.h"

// Plays MotorSynth through an ordinary audio component.
UCLASS(Transient)
class UOTMotorWave : public USoundWaveProcedural
{
    GENERATED_BODY()
public:
    UOTMotorWave(const FObjectInitializer& Init);
    virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio,int32 NumSamples) override;
    virtual Audio::EAudioMixerStreamDataFormat::Type GetGeneratedPCMDataFormat() const override { return Audio::EAudioMixerStreamDataFormat::Int16; }
    ot::audio::MotorSynth Synth;
};
