#include "MotorWave.h"

UOTMotorWave::UOTMotorWave(const FObjectInitializer& Init) : Super(Init)
{
    NumChannels=1;
    SetSampleRate(ot::audio::MotorSynth::Rate);
    Duration=INDEFINITELY_LOOPING_DURATION;
    bLooping=false;
}
int32 UOTMotorWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio,int32 NumSamples)
{
    // The base class consumes the whole of each answer before asking again.
    OutAudio.SetNumUninitialized(NumSamples*int32(sizeof(int16)),false);
    Synth.render(reinterpret_cast<int16*>(OutAudio.GetData()),NumSamples);
    return NumSamples;
}
