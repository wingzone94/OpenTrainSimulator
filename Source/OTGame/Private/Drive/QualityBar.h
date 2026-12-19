#pragma once

// Owned and polled by a single game viewport. AppKit never touches the world.
class FOTQualityBar {
    void* Controller=nullptr;
    void* Host=nullptr;
    int Selection=-1;
public:
    FOTQualityBar()=default;
    FOTQualityBar(const FOTQualityBar&)=delete;
    FOTQualityBar& operator=(const FOTQualityBar&)=delete;
    ~FOTQualityBar() { Hide(); }
    void Sync(void* NativeWindow,int Index);
    void Hide();
    int Consume();
    // Only used in the dedicated -OTDriveTest=touchbar functional check.
    struct FProbe {
        int Selected=-1;
        bool Attached=false,Visible=false,Key=false,Sent=false;
    };
    FProbe Probe(void* NativeWindow,int Tap=-1) const;
};
