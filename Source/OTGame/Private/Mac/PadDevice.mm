#include "Drive/PadDevice.h"
#import <Foundation/Foundation.h>
#import <GameController/GameController.h>
#import <CoreHaptics/CoreHaptics.h>
#include <CoreAudio/CoreAudio.h>
#include <IOKit/hid/IOHIDManager.h>
#include <mutex>

// Built without ARC, like the other Mac sources of this module. The state is
// shared by blocks that can outlive the owner, so it is reference counted.
namespace ot::pad {
namespace {
uint32_t crc32(const uint8_t* p,size_t n) {
    uint32_t c=~0u;
    auto add=[&](uint8_t b){c^=b;for(int i=0;i<8;++i)c=c>>1^(c&1?0xedb88320u:0u);};
    add(0xa2);
    while(n--)add(*p++);
    return ~c;
}
AudioDeviceID actuatorOutput() {
    AudioObjectPropertyAddress all={kAudioHardwarePropertyDevices,kAudioObjectPropertyScopeGlobal,0};
    UInt32 size=0;
    if(AudioObjectGetPropertyDataSize(kAudioObjectSystemObject,&all,0,nullptr,&size))return 0;
    std::vector<AudioDeviceID> ids(size/sizeof(AudioDeviceID));
    if(AudioObjectGetPropertyData(kAudioObjectSystemObject,&all,0,nullptr,&size,ids.data()))return 0;
    ids.resize(size/sizeof(AudioDeviceID));
    for(auto id:ids) {
        CFStringRef name=nullptr;UInt32 z=sizeof name;
        AudioObjectPropertyAddress p={kAudioObjectPropertyName,kAudioObjectPropertyScopeGlobal,0};
        if(AudioObjectGetPropertyData(id,&p,0,nullptr,&z,&name) || !name)continue;
        const bool match=CFStringFind(name,CFSTR("DualSense"),0).location!=kCFNotFound;
        CFRelease(name);
        if(!match)continue;
        AudioObjectPropertyAddress c={kAudioDevicePropertyStreamConfiguration,kAudioDevicePropertyScopeOutput,0};
        if(AudioObjectGetPropertyDataSize(id,&c,0,nullptr,&z) || z<sizeof(AudioBufferList))continue;
        std::vector<uint8_t> raw(z);
        if(AudioObjectGetPropertyData(id,&c,0,nullptr,&z,raw.data()))continue;
        const auto* list=reinterpret_cast<const AudioBufferList*>(raw.data());
        if(list->mNumberBuffers==1 && list->mBuffers[0].mNumberChannels==4)return id;
    }
    return 0;
}
}

struct Device::Impl {
    // Everything below "queue" is touched only on that queue.
    struct Core {
        std::mutex lock;
        id pad=nil;           // guarded by lock
        bool stop=false;      // guarded by lock
        std::atomic<int> output{0};
        std::atomic<bool> triggers{false};
        Synth* synth=nullptr; // cleared under audioLock before the owner dies
        dispatch_queue_t queue=dispatch_queue_create("opentrain.pad",DISPATCH_QUEUE_SERIAL);
        IOHIDManagerRef manager=nullptr;
        IOHIDDeviceRef hid=nullptr;
        bool bluetooth=false;
        uint8_t sequence=0;
        AudioDeviceID audio=0;
        AudioDeviceIOProcID proc=nullptr;
        double rate=48000;
        id engines[2]={nil,nil},players[2]={nil,nil};
        ~Core() { [pad release]; dispatch_release(queue); }

        static OSStatus io(AudioObjectID,const AudioTimeStamp*,const AudioBufferList*,const AudioTimeStamp*,
                           AudioBufferList* out,const AudioTimeStamp*,void* self) {
            auto* core=static_cast<Core*>(self);
            for(UInt32 b=0;b<out->mNumberBuffers;++b)std::memset(out->mBuffers[b].mData,0,out->mBuffers[b].mDataByteSize);
            if(out->mNumberBuffers!=1 || out->mBuffers[0].mNumberChannels!=4)return 0;
            // Channels 1 and 2 are the pad's speaker and headphones: silent.
            auto* p=static_cast<float*>(out->mBuffers[0].mData);
            core->synth->render(p+2,p+3,int(out->mBuffers[0].mDataByteSize/16),4,core->rate);
            return 0;
        }
        void openWave() {
            if(proc || !hid || bluetooth)return;
            audio=actuatorOutput();
            if(!audio)return;
            Float64 hz=0;UInt32 z=sizeof hz;
            AudioObjectPropertyAddress p={kAudioDevicePropertyNominalSampleRate,kAudioObjectPropertyScopeGlobal,0};
            if(!AudioObjectGetPropertyData(audio,&p,0,nullptr,&z,&hz) && hz>8000)rate=hz;
            if(AudioDeviceCreateIOProcID(audio,io,this,&proc) || !proc)return;
            // Any report without the rumble bits hands the actuators to audio.
            write(Trigger::off(),Trigger::off());
            if(AudioDeviceStart(audio,proc)){AudioDeviceDestroyIOProcID(audio,proc);proc=nullptr;return;}
            output=int(Output::Waveform);
        }
        bool write(const Trigger::Bytes& left,const Trigger::Bytes& right) {
            if(!hid)return false;
            uint8_t r[78]={};
            const int base=bluetooth?2:0;
            if(bluetooth){r[0]=0x31;r[1]=uint8_t(sequence++<<4);r[2]=0x10;}else r[0]=2;
            r[base+1]=0x0c;
            std::copy(right.begin(),right.end(),r+base+11);
            std::copy(left.begin(),left.end(),r+base+22);
            if(bluetooth) {
                const uint32_t c=crc32(r,74);
                for(int i=0;i<4;++i)r[74+i]=uint8_t(c>>(8*i));
            }
            return IOHIDDeviceSetReport(hid,kIOHIDReportTypeOutput,r[0],r,bluetooth?78:48)==kIOReturnSuccess;
        }
        void openEngines() {
            if(@available(macOS 11.0,*)) {
                GCDeviceHaptics* haptics=[(GCController*)current() haptics];
                if(!haptics)return;
                NSSet* where=haptics.supportedLocalities;
                const bool pair=[where containsObject:GCHapticsLocalityLeftHandle] && [where containsObject:GCHapticsLocalityRightHandle];
                bool any=false;
                for(int side=0;side<(pair?2:1);++side) {
                    CHHapticEngine* e=[haptics createEngineWithLocality:pair?(side?GCHapticsLocalityRightHandle:GCHapticsLocalityLeftHandle):GCHapticsLocalityDefault];
                    NSError* error=nil;
                    e.playsHapticsOnly=YES;
                    if(!e || ![e startAndReturnError:&error])continue;
                    CHHapticEventParameter* i=[[[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticIntensity value:1.f] autorelease];
                    CHHapticEventParameter* s=[[[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticSharpness value:.5f] autorelease];
                    CHHapticEvent* hold=[[[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticContinuous
                        parameters:@[i,s] relativeTime:0 duration:20] autorelease];
                    CHHapticPattern* pattern=[[[CHHapticPattern alloc] initWithEvents:@[hold] parameters:@[] error:&error] autorelease];
                    id<CHHapticAdvancedPatternPlayer> player=[e createAdvancedPlayerWithPattern:pattern error:&error];
                    if(!player)continue;
                    player.loopEnabled=YES;
                    drive(player,0,.5f);
                    if(![player startAtTime:0 error:&error])continue;
                    engines[side]=[e retain];players[side]=[(id)player retain];
                    any=true;
                }
                if(any)output=int(Output::Engine);
            }
        }
        static void drive(id player,float level,float sharp) {
            if(@available(macOS 11.0,*)) {
                CHHapticDynamicParameter* a=[[[CHHapticDynamicParameter alloc]
                    initWithParameterID:CHHapticDynamicParameterIDHapticIntensityControl value:level relativeTime:0] autorelease];
                CHHapticDynamicParameter* b=[[[CHHapticDynamicParameter alloc]
                    initWithParameterID:CHHapticDynamicParameterIDHapticSharpnessControl value:sharp-.5f relativeTime:0] autorelease];
                [(id<CHHapticAdvancedPatternPlayer>)player sendParameters:@[a,b] atTime:0 error:nil];
            }
        }
        id current() { std::lock_guard<std::mutex> g(lock);return [[pad retain] autorelease]; }
        void close() {
            write(Trigger::off(),Trigger::off());
            if(proc){AudioDeviceStop(audio,proc);AudioDeviceDestroyIOProcID(audio,proc);proc=nullptr;}
            for(int i=0;i<2;++i) {
                if(@available(macOS 11.0,*)) {
                    [(id<CHHapticAdvancedPatternPlayer>)players[i] stopAtTime:0 error:nil];
                    [(CHHapticEngine*)engines[i] stopWithCompletionHandler:nil];
                }
                [players[i] release];[engines[i] release];
                players[i]=engines[i]=nil;
            }
            if(hid){CFRelease(hid);hid=nullptr;}
            if(manager){IOHIDManagerClose(manager,0);CFRelease(manager);manager=nullptr;}
            output=0;triggers=false;
        }
        void open(bool sony) {
            close();
            if(sony) {
                manager=IOHIDManagerCreate(nullptr,0);
                NSMutableArray* match=[NSMutableArray array];
                for(int product:{0x0ce6,0x0df2})
                    [match addObject:@{@kIOHIDVendorIDKey:@0x054c,@kIOHIDProductIDKey:@(product)}];
                IOHIDManagerSetDeviceMatchingMultiple(manager,(CFArrayRef)match);
                if(IOHIDManagerOpen(manager,0)==kIOReturnSuccess) {
                    CFSetRef found=IOHIDManagerCopyDevices(manager);
                    if(found && CFSetGetCount(found)==1) {
                        const void* first=nullptr;CFSetGetValues(found,&first);
                        hid=(IOHIDDeviceRef)CFRetain(first);
                        NSString* wire=(NSString*)IOHIDDeviceGetProperty(hid,CFSTR(kIOHIDTransportKey));
                        bluetooth=![wire isKindOfClass:NSString.class] || ![wire isEqualToString:@"USB"];
                        triggers=write(Trigger::off(),Trigger::off());
                    }
                    if(found)CFRelease(found);
                }
                openWave();
            }
            if(!output)openEngines();
        }
    };
    std::shared_ptr<Core> core=std::make_shared<Core>();
    double scan=0,sent=0;
    Trigger::Bytes sentLeft{},sentRight{};
    float sentLevel[2]={};
    bool asleep=true;
    template<class F> void later(F work) {
        auto shared=core;
        dispatch_async(core->queue,^{ @autoreleasepool { work(*shared); } });
    }
};

Device::Device(const Bank& bank):touch(bank),impl(new Impl) { impl->core->synth=&touch; }
Device::~Device() {
    auto shared=impl->core;
    { std::lock_guard<std::mutex> g(shared->lock);shared->stop=true; }
    // The audio callback reads our synth, so wait until it has stopped.
    dispatch_sync(shared->queue,^{ @autoreleasepool { shared->close(); } });
}
Output Device::output() const { return Output(impl->core->output.load()); }
bool Device::triggers() const { return impl->core->triggers; }

const Reading& Device::poll() { @autoreleasepool {
    const double now=CFAbsoluteTimeGetCurrent();
    if(now>=impl->scan) {
        impl->scan=now+1.;
        auto shared=impl->core;
        // The list of controllers belongs to the main thread.
        dispatch_async(dispatch_get_main_queue(),^{ @autoreleasepool {
            if(@available(macOS 11.0,*)) {
                GCController* best=nil;
                for(GCController* c in GCController.controllers)
                    if(c.extendedGamepad || c.physicalInputProfile.buttons[GCInputButtonA])
                        if(!best || c==GCController.current)best=c;
                bool sony=false;
                {
                    std::lock_guard<std::mutex> g(shared->lock);
                    if(shared->stop || shared->pad==best)return;
                    [shared->pad release];shared->pad=[best retain];
                    if(@available(macOS 11.3,*))sony=[best.extendedGamepad isKindOfClass:GCDualSenseGamepad.class];
                }
                // Otherwise macOS holds these two presses back to look for its
                // own gestures, and delivers them late and together.
                for(NSString* name in @[GCInputButtonMenu,GCInputButtonOptions])
                    best.physicalInputProfile.buttons[name].preferredSystemGestureState=GCSystemGestureStateDisabled;
                const bool connected=best!=nil;
                dispatch_async(shared->queue,^{ @autoreleasepool {
                    if(connected)shared->open(sony);else shared->close();
                } });
            }
        } });
    }
    Reading r;
    if(@available(macOS 11.0,*)) {
        GCController* pad=(GCController*)impl->core->current();
        GCPhysicalInputProfile* in=pad.physicalInputProfile;
        if(in) {
            r.connected=true;
            NSDictionary<NSString*,GCControllerButtonInput*>* b=in.buttons;
            auto on=[&](NSString* name){return bool(b[name].pressed);};
            auto set=[&](Key k,bool v){r.down[int(k)]=v;};
            set(Key::South,on(GCInputButtonA));set(Key::East,on(GCInputButtonB));
            set(Key::West,on(GCInputButtonX));set(Key::North,on(GCInputButtonY));
            set(Key::L1,on(GCInputLeftShoulder));set(Key::R1,on(GCInputRightShoulder));
            set(Key::L3,on(GCInputLeftThumbstickButton));set(Key::R3,on(GCInputRightThumbstickButton));
            set(Key::Menu,on(GCInputButtonMenu));set(Key::Options,on(GCInputButtonOptions));
            GCControllerDirectionPad* d=in.dpads[GCInputDirectionPad];
            GCControllerDirectionPad* stick=in.dpads[GCInputLeftThumbstick];
            auto way=[](GCControllerButtonInput* a,GCControllerButtonInput* s){return a.pressed || s.value>.62f;};
            set(Key::Up,way(d.up,stick.up));set(Key::Down,way(d.down,stick.down));
            set(Key::Left,way(d.left,stick.left));set(Key::Right,way(d.right,stick.right));
            GCControllerDirectionPad* look=in.dpads[GCInputRightThumbstick];
            r.rightX=look.xAxis.value;r.rightY=look.yAxis.value;
            GCControllerButtonInput* l=b[GCInputLeftTrigger];
            GCControllerButtonInput* t=b[GCInputRightTrigger];
            r.l2=l.value;r.r2=t.value;
            NSString* kind=pad.productCategory;
            r.nintendo=[kind containsString:@"Switch"] || [kind containsString:@"Joy-Con"];
            r.digitalTriggers=r.nintendo || (l && !l.analog);
            // Position and letter differ on these pads. Ask for the letter.
            bool letters=false;
            if(r.nintendo)letters=[b[GCInputButtonB].unmappedLocalizedName hasPrefix:@"A"] ||
                [b[GCInputButtonB].localizedName hasPrefix:@"A"];
            set(Key::Confirm,r.down[int(letters?Key::East:Key::South)]);
            set(Key::Cancel,r.down[int(letters?Key::South:Key::East)]);
        }
    }
    return last=r;
} }

void Device::feel(const Feel& now,float dt) {
    if(!last.connected)return;
    impl->asleep=false;
    touch.set(now);
    if(output()==Output::Engine) {
        // The same waveform, reduced to its level and brightness per frame.
        float l[512],r[512];
        const int n=std::clamp(int(dt*4000.f),16,512);
        touch.render(l,r,n,1,4000.);
        float level[2],sharp[2];
        for(int side=0;side<2;++side) {
            const float* x=side?r:l;
            double sum=0;int turns=0;
            for(int i=0;i<n;++i){sum+=x[i]*x[i];turns+=i && (x[i]>0)!=(x[i-1]>0);}
            level[side]=std::min(1.f,1.7f*float(std::sqrt(sum/n)));
            sharp[side]=std::clamp((turns*2000.f/n-45.f)/160.f,0.f,1.f);
        }
        const float a=level[0],b=level[1],c=sharp[0],d=sharp[1];
        if(a+b>.004f || impl->sentLevel[0]+impl->sentLevel[1]>.004f)
            impl->later([=](Impl::Core& core) {
                const bool pair=core.players[1]!=nil;
                Impl::Core::drive(core.players[0],pair?a:std::max(a,b),pair?c:std::max(c,d));
                if(pair)Impl::Core::drive(core.players[1],b,d);
            });
        impl->sentLevel[0]=a;impl->sentLevel[1]=b;
    }
    // At most twenty changes a second reach the triggers.
    const double t=CFAbsoluteTimeGetCurrent();
    if(!triggers() || t<impl->sent+.05)return;
    const auto left=Trigger::brakeSide(now),right=Trigger::powerSide(now);
    if(left==impl->sentLeft && right==impl->sentRight)return;
    impl->sentLeft=left;impl->sentRight=right;impl->sent=t;
    impl->later([=](Impl::Core& core){core.write(left,right);});
}
void Device::rest() {
    if(impl->asleep)return;
    impl->asleep=true;
    touch.set({});touch.silence();
    impl->sentLeft=impl->sentRight=Trigger::off();
    impl->sentLevel[0]=impl->sentLevel[1]=0;
    impl->later([](Impl::Core& core) {
        core.write(Trigger::off(),Trigger::off());
        for(id player:core.players)if(player)Impl::Core::drive(player,0,.5f);
    });
}
}
