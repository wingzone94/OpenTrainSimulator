#pragma once

// Keep the old numeric IDs for saved settings and -OTPreset. Only the
// three entries below are selectable, in the same order on all inputs.
enum class EOTQualityPreset : int { Low = 0, Medium = 1, High = 2, Ultra = 3 };

struct FOTQualityMode {
    EOTQualityPreset Preset;
    const char* Label;
    int Resolution;
    int MaxFps;
};
inline constexpr FOTQualityMode OTQualityModes[]={
    {EOTQualityPreset::Low,   "スタンダード", 0, 30},
    {EOTQualityPreset::High,  "ウルトラ",     0, 60},
    {EOTQualityPreset::Ultra, "プライム",     2, 60}
};
inline constexpr int OTQualityCount=sizeof(OTQualityModes)/sizeof(OTQualityModes[0]);
inline constexpr int OTResolutions[][2]={{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
inline constexpr int OTQualityIndex(EOTQualityPreset P) {
    for (int I=0;I<OTQualityCount;++I) if (OTQualityModes[I].Preset==P) return I;
    return 0;
}

inline constexpr EOTQualityPreset NextQuality(EOTQualityPreset Current,int Delta) {
    return OTQualityModes[(OTQualityIndex(Current)+Delta+OTQualityCount)%OTQualityCount].Preset;
}

struct FOTGraphicsSettings {
    EOTQualityPreset Preset = EOTQualityPreset::Low;
    int ViewDistanceTiles = 2;
    bool Shadows = false;
    int AntiAliasing = 2; // 0 off, 1 FXAA, 2 TAA
    int TextureQuality = 1;
    int ScreenPercentage = 100;
    bool TemporalUpsampling=false;
    bool AutoInner=true;   // lower the inner size when the GPU falls behind
    bool FullScreen=false;
    bool RainDrops = true;
    int Foliage = 1;
    bool VSync = false;
    int Resolution = OTQualityModes[0].Resolution;
    int Reflections = 1;
    int MaxFps = OTQualityModes[0].MaxFps; // Explicit zero is uncapped.

    static FOTGraphicsSettings FromPreset(EOTQualityPreset P) {
        FOTGraphicsSettings S;
        const auto& Mode=OTQualityModes[OTQualityIndex(P)];
        S.Preset=P;
        S.Resolution=Mode.Resolution;
        S.MaxFps=Mode.MaxFps;
        if (P!=EOTQualityPreset::Low) {
            S.AntiAliasing=2;
            S.Foliage=2;
            S.ViewDistanceTiles=3;
            S.TextureQuality=2;
        }
        if (P==EOTQualityPreset::High || P==EOTQualityPreset::Ultra) {
            S.ViewDistanceTiles=4;
            S.TextureQuality=3;
            S.Reflections=2;
            S.Shadows=P==EOTQualityPreset::Ultra;
            if (P==EOTQualityPreset::High) {
                S.ViewDistanceTiles=3;
                S.Foliage=1;
            }
        } else if (P==EOTQualityPreset::Medium) {
            // Historical benchmark profile, not a fourth selectable mode.
            S.Resolution=2;
            S.MaxFps=0;
        }
        return S;
    }

    // Profiles predating target_version had no cap by default. Carry over
    // explicit nondefault sizes and caps, plus all independent overrides.
    void UpgradeLegacyTargets(bool HasResolution,bool HasCap) {
        const int OldSize=Preset==EOTQualityPreset::Low?0:Preset==EOTQualityPreset::Ultra?4:2;
        if (Preset==EOTQualityPreset::Medium) Preset=EOTQualityPreset::Low;
        const auto& Mode=OTQualityModes[OTQualityIndex(Preset)];
        if (!HasResolution || Resolution==OldSize) Resolution=Mode.Resolution;
        if (!HasCap || MaxFps==0) MaxFps=Mode.MaxFps;
    }
};
