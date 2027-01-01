// Accelerated fixed-step service and paused photo checkpoints. Never inject an
// opponent or warp to the target. This test is NOT a performance measurement.
if(D.TestMode==TEXT("extension")){
    namespace B3Check=ot::game::expansion;
    int SlotCheck=B3Check::First,UntilM=-1,FocusM=-1;
    FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),SlotCheck);
    FParse::Value(FCommandLine::Get(),TEXT("OTLastM="),UntilM);
    if(D.TestTicks==1){
        D.FujiPhotos=D.FujiSettle=0;
        FString Marks;
        if(FParse::Value(FCommandLine::Get(),TEXT("OTFocusList="),Marks,false)){
            TArray<FString> Tokens;
            Marks.ParseIntoArray(Tokens,TEXT("+"),true);
            for(const FString& Token:Tokens){
                int32 MarkM=0;
                if(!LexTryParseString(MarkM,*Token) || MarkM<0 || D.ProbeStops.Num()>=700 ||
                   (D.ProbeStops.Num() && MarkM<=D.ProbeStops.Last())){
                    D.FinishTestAndExit(TEXT("extension_marks_failed_report.json"));return;
                }
                D.ProbeStops.Add(MarkM);
            }
        }else if(FParse::Value(FCommandLine::Get(),TEXT("OTFocusM="),FocusM) && FocusM>=0)D.ProbeStops.Add(FocusM);
    }
    int FilmStart=-1,FilmStep=15;
    const bool Film=FParse::Value(FCommandLine::Get(),TEXT("OTVideoFrom="),FilmStart);
    FParse::Value(FCommandLine::Get(),TEXT("OTVideoTicks="),FilmStep);
    if(Film && (FilmStart<0 || UntilM<=FilmStart || FilmStep<1 || FilmStep>3600 ||
       D.ProbeStops.Num()>0 || FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))){
        D.FinishTestAndExit(TEXT("extension_video_args_failed_report.json"));return;
    }
    const bool WithPhotos=!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos"));
    const bool WithMeetPhotos=WithPhotos && !FParse::Param(FCommandLine::Get(),TEXT("OTSkipMeetPhotos"));
    const bool ShowInstruments=!FParse::Param(FCommandLine::Get(),TEXT("OTWithoutHud"));
    if(D.TestTicks==1){
        if(SlotCheck<0 || SlotCheck>B3Check::LastTrial || !D.Switch(SlotCheck) || !D.Run->setAutomatic(true)){
            D.FinishTestAndExit(TEXT("extension_start_failed_report.json"));return;
        }
        int UnitCheck=0,TimeCheck=1,WeatherCheck=0,MapCheck=0;
        FParse::Value(FCommandLine::Get(),TEXT("OTUnit="),UnitCheck);
        FParse::Value(FCommandLine::Get(),TEXT("OTTime="),TimeCheck);
        FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),WeatherCheck);
        FParse::Value(FCommandLine::Get(),TEXT("OTMapStyle="),MapCheck);
        D.TimeOfDay=static_cast<EOTTimeOfDay>(FMath::Clamp(TimeCheck,0,3));
        D.Weather=ot::weather::fromId(WeatherCheck);
        D.World.Quiet=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
        D.DistanceUnit=FMath::Clamp(UnitCheck,0,2);D.MapStyle=FMath::Clamp(MapCheck,0,2);
        D.ShowNavigation=true;D.ShowTelemetry=false;
    }
    const auto& SimCheck=D.Run->state();
    const auto& SnapCheck=SimCheck.currentSnapshot();
    const auto& ServiceCheck=SimCheck.service();
    auto DrawCheck=[&](int CameraIndex,float GapCheck=-1.f,float YawCheck=0.f){
        D.View=CameraIndex;D.HideHud=CameraIndex!=0 || !ShowInstruments || GapCheck>0.f;
        D.LastThrottle=static_cast<float>(D.Run->controls().throttle);
        D.LastBrake=static_cast<float>(D.Run->controls().brake);
        D.World.MeetCameraM=GapCheck;D.World.Cab.yaw=YawCheck;
        if(CameraIndex==0 && FParse::Param(FCommandLine::Get(),TEXT("OTClearCab")))
            D.World.Cab.mode=ot::game::CabMode::Clear;
        ot::present::UpdateContext(SnapCheck.pathM,D.LastGtMs,D.LastRtMs,D.LastGpuMs);
        D.World.Update(Camera,SimCheck,D.Run->pack().get(),D.Generation,D.View,-1,D.Angle,D.Radius,D.LastThrottle,D.LastBrake);
    };
    // Fixed lenses at the starting point for visual regression. These
    // explicit photo frames are never interleaved with scored driving.
    // Optional stationary camera timings only. Exclude the accelerated work,
    // the first ten frames after a camera change and the subsequent screenshot.
    const bool StillStats=WithPhotos && FParse::Param(FCommandLine::Get(),TEXT("OTStillStats"));
    const int PhotoFrames=StillStats?50:10;
    auto RecordStill=[&](int Key,int Direction){
        if(!StillStats || D.SettleFrames%PhotoFrames<10)return;
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"still_frame\",\"key\":%d,\"yaw\":%d,\"m\":%.2f,\"ms\":%.4f,\"gpu_ms\":%.4f,\"draws\":%d,\"primitives\":%d,\"rss_mib\":%.2f}"),
            Key,Direction,SnapCheck.pathM,D.FrameMs,D.LastGpuMs,D.LastDrawCalls,D.LastPrimitives,D.CurrentPhysicalBytes/1048576.));
    };
    const bool Study=WithPhotos && FParse::Param(FCommandLine::Get(),TEXT("OTVehicleStudy"));
    const bool Profiles=Study && FParse::Param(FCommandLine::Get(),TEXT("OTCabProfiles"));
    // Extra sides are opt-in. Keep the existing study order for paired captures.
    const bool BothSides=Profiles && FParse::Param(FCommandLine::Get(),TEXT("OTCabReturns"));
    const int InitialViews=BothSides?16:Profiles?10:Study?8:3;
    if(D.CheckIndex<InitialViews){
        constexpr int Views[]={1,2,0,1,1,1,1,1,1,1,1,1,1,1,1,1};
        const TCHAR* Images[]={TEXT("Exterior.png"),TEXT("Saloon.png"),TEXT("Cab.png"),
            TEXT("Front.png"),TEXT("Quarter.png"),TEXT("Flank.png"),TEXT("Rear.png"),TEXT("Roof.png"),
            TEXT("Profile.png"),TEXT("Broadside.png"),TEXT("GuardProfile.png"),TEXT("GuardBroadside.png"),
            TEXT("RearDriver.png"),TEXT("RearGuard.png"),TEXT("EndPocket.png"),TEXT("MiddleBay.png")};
        static_assert(UE_ARRAY_COUNT(Views)==UE_ARRAY_COUNT(Images), "Inspection lens labels");
        D.World.BoardCamera=D.CheckIndex<3?-1:5+(D.CheckIndex-3);
        // Optional inspection lenses for stations with a board or mast in the sight line.
        // They affect only these photos. Preserve the standard Exterior baseline.
        if(Study && D.CheckIndex>=4 && D.CheckIndex<=6 &&
            FParse::Param(FCommandLine::Get(),TEXT("OTStudyClose")))D.World.BoardCamera+=4;
        if(Profiles && D.CheckIndex>=8)D.World.BoardCamera=13+D.CheckIndex-8;
        DrawCheck(Views[D.CheckIndex]);
        D.World.BoardCamera=-1;
        if(++D.SettleFrames<(WithPhotos?11:2))return;
        if(WithPhotos)RequestShot(Images[D.CheckIndex]);
        ++D.CheckIndex;D.SettleFrames=0;return;
    }
    const auto& LineCheck=D.World.DisplayAlignment();
    const auto& PathCheck=SimCheck.resolvedPath();
    auto RemainingMeet=[&](B3Check::Meeting& HitCheck)->double{
        const double Here=LineCheck.location(SnapCheck.pathM);
        HitCheck=B3Check::encounter(LineCheck.Branch,PathCheck,ServiceCheck,Here,SnapCheck.tick);
        if(!HitCheck.train || D.ProbePasses.Contains(int32(HitCheck.train-B3Check::Traffic)))return 1.e9;
        return HitCheck.front-Here;
    };
    const bool FocusPending=D.ProbeStops.IsValidIndex(D.CheckIndex-InitialViews);
    if(FocusPending)FocusM=D.ProbeStops[D.CheckIndex-InitialViews];
    auto ReachedCheck=[&](){
        return SnapCheck.phase==ot::sim::RunPhase::Completed || (UntilM>=0 && SnapCheck.pathM>=UntilM);
    };
    if(D.TestTicks>(Film?18000:2800) || (FocusPending && (FocusM>PathCheck.totalLengthM || (UntilM>=0 && FocusM>UntilM)))){
        D.FinishTestAndExit(TEXT("extension_limit_failed_report.json"));return;
    }
    if(ReachedCheck() && !FocusPending){
        const bool Ended=SnapCheck.phase==ot::sim::RunPhase::Completed;
        int ExpectedPasses=0;
        // Matches meetingTime: an intermediate origin skips earlier encounters.
        const double OriginM=PathCheck.cumulativeM[ServiceCheck.calls.front().vertex];
        bool AllPassesSeen=true;
        for(const auto& Opposing:B3Check::Traffic){
            if(Opposing.route!=LineCheck.Branch.kind() || Opposing.at(LineCheck.Branch)<OriginM)continue;
            if(Opposing.era!=B3Check::MeetEra::Any && Opposing.era!=B3Check::regionalEra(B3Check::working(ServiceCheck.id)))continue;
            ++ExpectedPasses;
            if(!D.ProbePasses.Contains(int32(&Opposing-B3Check::Traffic)))AllPassesSeen=false;
        }
        const bool ValidEnd=!D.World.Fleet.Missing && !D.World.Audio.Missing &&
            (Ended?(SimCheck.stopRecords().size()+1==ServiceCheck.calls.size() &&
                FMath::Abs(SnapCheck.displayPathM-PathCheck.totalLengthM)<.01 && AllPassesSeen && D.ProbePasses.Num()==ExpectedPasses):
                (UntilM>=0 && SnapCheck.pathM>=UntilM));
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"extension\",\"id\":\"%s\",\"slot\":%d,\"meets\":%d,\"expected\":%d,\"stops\":%d,\"calls\":%d,\"m\":%.2f,\"end\":%d,\"valid\":%d}"),
            UTF8_TO_TCHAR(ServiceCheck.id.c_str()),SlotCheck,D.ProbePasses.Num(),ExpectedPasses,int(SimCheck.stopRecords().size()),
            int(ServiceCheck.calls.size()),SnapCheck.displayPathM,int(Ended),int(ValidEnd)));
        D.FinishTestAndExit(ValidEnd?TEXT("extension_report.json"):TEXT("extension_end_failed_report.json"));return;
    }
    // All three directions at one simulation tick. No seek, pose injection or audio.
    // Restrict the step count so slow hosts cannot skip a requested tick.
    if(Film && SnapCheck.pathM>=FilmStart && SnapCheck.tick>=D.FilmNext){
        if(D.FilmFrame>=2500){D.FinishTestAndExit(TEXT("extension_video_limit_failed_report.json"));return;}
        const int Direction=D.FilmView/2;
        const int FilmYaw=Direction==1?-82:Direction==2?82:0;
        DrawCheck(0,-1.f,float(FilmYaw));
        if(++D.FilmView%2==0){
            RequestShot(*FString::Printf(TEXT("Ride_%d_%06d.png"),Direction,D.FilmFrame));
            if(D.FilmView==6){
                D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"ride_frame\",\"frame\":%d,\"tick\":%llu,\"m\":%.3f}"),
                    D.FilmFrame,static_cast<unsigned long long>(SnapCheck.tick),SnapCheck.pathM));
                D.FilmView=0;++D.FilmFrame;
                D.FilmNext=SnapCheck.tick+FilmStep;
            }
        }
        return;
    }
    const double StartM=SnapCheck.pathM,ClockStart=FPlatformTime::Seconds();
    const auto StartTick=SnapCheck.tick;
    B3Check::Meeting HitCheck;
    // -OTDoorsOpen: take the photo at the first stop once the leaves are open.
    const bool DoorShot=FocusPending && FParse::Param(FCommandLine::Get(),TEXT("OTDoorsOpen"));
    // Capture both ends during a real stop, including any skipped dwell.
    const bool InspectFuji=WithPhotos && FParse::Param(FCommandLine::Get(),TEXT("OTFujiTurn"));
    auto FujiPending=[&](){
        if(!InspectFuji || SnapCheck.phase!=ot::sim::RunPhase::Stopped ||
            !LineCheck.fuji.active || FMath::Abs(SnapCheck.pathM-LineCheck.fuji.stopM)>3.)return false;
        const auto Turn=ot::rail::FujisawaTurn::read(SimCheck);
        return (D.FujiPhotos & (Turn.outbound?2:1))==0;
    };
    for(int Iter=0;Iter<3800 &&
           (!Film || SnapCheck.pathM<FilmStart || SnapCheck.tick<D.FilmNext) && !FujiPending() && !(DoorShot && SnapCheck.pathM>50. && SnapCheck.speedMps<=0. && Iter>=12) && !ReachedCheck() && SnapCheck.pathM<StartM+394. &&
           (!FocusPending || DoorShot || SnapCheck.pathM<FocusM) && RemainingMeet(HitCheck)>16.;++Iter){
        if(Iter && Iter%64==0 && FPlatformTime::Seconds()-ClockStart>.013)break;
        if(D.Run->advance(ot::sim::kFixedDt,{})!=1 || SnapCheck.phase==ot::sim::RunPhase::Failed){
            D.FinishTestAndExit(TEXT("extension_tick_failed_report.json"));return;
        }
    }
    D.Timing.observe(StartM,StartTick,SnapCheck.pathM,SnapCheck.tick);
    D.MaxPathRecorded=FMath::Max(D.MaxPathRecorded,SnapCheck.pathM);
    if(FujiPending()){
        DrawCheck(0);
        if(++D.FujiSettle<10)return;
        const auto& T=LineCheck.fuji;
        const auto Pose=LineCheck.cab(SnapCheck.pathM);
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"fuji_cab\",\"outbound\":%d,\"m\":%.3f,\"x\":%.3f,\"y\":%.3f,\"yaw\":%.2f,\"right\":%d,\"tick\":%llu}"),
            int(T.outbound),SnapCheck.pathM,Pose.p.x,Pose.p.y,Pose.axis.degrees(),int(LineCheck.rightAtStop(SnapCheck.pathM)),
            static_cast<unsigned long long>(SnapCheck.tick)));
        RequestShot(T.outbound?TEXT("FujisawaDeparture.png"):TEXT("FujisawaArrival.png"));
        D.FujiPhotos|=T.outbound?2:1;
        D.FujiSettle=0;return;
    }
    if(DoorShot?SnapCheck.pathM>50. && D.World.Fleet.DoorOpen>.99f:FocusPending && (SnapCheck.pathM>=FocusM || ReachedCheck())){
        int ViewCheck=0;
        FParse::Value(FCommandLine::Get(),TEXT("OTView="),ViewCheck);
        // -OTLens=x+y+z+x+y+z (cm): eye and aim for station and lineside photos.
        FString LensText;
        if(FParse::Value(FCommandLine::Get(),TEXT("OTLens="),LensText,false)){
            TArray<FString> Lens;
            LensText.ParseIntoArray(Lens,TEXT("+"),true);
            if(Lens.Num()==6){
                D.World.LensEye=FVector(FCString::Atof(*Lens[0]),FCString::Atof(*Lens[1]),FCString::Atof(*Lens[2]));
                D.World.LensAim=FVector(FCString::Atof(*Lens[3]),FCString::Atof(*Lens[4]),FCString::Atof(*Lens[5]));
                D.World.BoardCamera=40;ViewCheck=1;
            }
        }
        // Photograph all three headings without advancing the simulation.
        const bool WindowsCheck=WithPhotos && ViewCheck==0 && !DoorShot &&
            FParse::Param(FCommandLine::Get(),TEXT("OTWindowViews"));
        const int HeadingCheck=WindowsCheck?D.SettleFrames/PhotoFrames:0;
        const float YawCheck=HeadingCheck==1?-82.f:HeadingCheck==2?82.f:0.f;
        DrawCheck(FMath::Clamp(ViewCheck,0,4),-1.f,YawCheck);
        D.World.BoardCamera=-1;
        RecordStill(FocusM,int(YawCheck));
        if(++D.SettleFrames%(WithPhotos?PhotoFrames:2)!=0)return;
        if(WindowsCheck){
            const TCHAR* SuffixCheck=HeadingCheck==0?TEXT("Front"):HeadingCheck==1?TEXT("Left"):TEXT("Right");
            RequestShot(*FString::Printf(TEXT("Focus_%05d_%s.png"),FocusM,SuffixCheck));
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"window\",\"slot\":%d,\"key\":%d,\"m\":%.3f,\"yaw\":%.0f,\"tick\":%llu}"),
                SlotCheck,FocusM,SnapCheck.pathM,YawCheck,static_cast<unsigned long long>(SnapCheck.tick)));
            if(HeadingCheck<2)return;
        }
        const auto FocusHud=ot::sim::buildHudDisplay(SnapCheck,ServiceCheck,PathCheck,SimCheck.nodeNames());
        const double LeftM=FocusHud.remainingM.value_or(-1.);
        const auto DistanceText=ot::settings::remaining(LeftM,D.DistanceUnit);
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"checkpoint\",\"key\":%d,\"m\":%.2f,\"kmh\":%.2f,\"tick\":%llu,\"cap\":%.1f,\"unit\":%d,\"left\":%.5f,\"text\":\"%s\"}"),
            FocusM,SnapCheck.pathM,SnapCheck.speedMps*3.6,static_cast<unsigned long long>(SnapCheck.tick),
            SnapCheck.limitMps.value_or(0.)*3.6,D.DistanceUnit,LeftM,UTF8_TO_TCHAR(DistanceText.c_str())));
        // Log the two displayed notices, in the same order and at the same
        // playhead as the map. The report holds no hidden list of crossed roads.
        const double NavAt=SnapCheck.displayPathM;
        const auto NavState=ot::nav::context(LineCheck,PathCheck,NavAt);
        for(int RowIdx=0;RowIdx<2;++RowIdx){
            const auto Badge=NavState.passing(RowIdx,NavAt,SnapCheck.speedMps);
            if(!Badge.road)break;
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"road\",\"key\":%d,\"m\":%.6f,\"row\":%d,\"name\":\"%s\",\"at\":%.5f,\"left\":%d,\"under\":%d}"),
                FocusM,NavAt,RowIdx,UTF8_TO_TCHAR(Badge.road->label),Badge.at,Badge.metresLeft(NavAt),int(Badge.underground)));
        }
        if(NavState.bore.name){
            const auto LeftText=ot::settings::remaining(NavState.bore.remaining,D.DistanceUnit);
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"bore\",\"key\":%d,\"name\":\"%s\",\"left\":%.5f,\"text\":\"%s\"}"),
                FocusM,UTF8_TO_TCHAR(NavState.bore.name),NavState.bore.remaining,UTF8_TO_TCHAR(LeftText.c_str())));
        }
        if(WithPhotos && !WindowsCheck)RequestShot(*FString::Printf(TEXT("Focus_%05d.png"),FocusM));
        ++D.CheckIndex;D.SettleFrames=0;return;
    }
    const double GapM=RemainingMeet(HitCheck);
    DrawCheck(0,GapM<=16.?float(GapM):-1.f);
    if(GapM>16.)return;
    const bool Seen=D.World.BranchSeenIndex==int32(HitCheck.train-B3Check::Traffic);
    if(WithMeetPhotos && Seen)RecordStill(-1-int(HitCheck.train-B3Check::Traffic),0);
    if(++D.SettleFrames<(WithMeetPhotos?PhotoFrames:2) || (!Seen && D.SettleFrames<60))return;
    const bool ValidMeet=Seen && GapM>=14. && !D.World.Fleet.Missing;
    const int PassId=int(HitCheck.train-B3Check::Traffic);
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"encounter\",\"slot\":%d,\"index\":%d,\"stock\":\"%s\",\"cars\":%d,\"tick\":%llu,\"m\":%.2f,\"gap\":%.2f,\"seen\":%d,\"valid\":%d}"),
        SlotCheck,PassId,UTF8_TO_TCHAR(HitCheck.train->mesh()),HitCheck.train->cars(),static_cast<unsigned long long>(SnapCheck.tick),
        SnapCheck.pathM,GapM,int(Seen),int(ValidMeet)));
    if(!ValidMeet){D.FinishTestAndExit(TEXT("extension_meet_failed_report.json"));return;}
    if(WithMeetPhotos)RequestShot(*FString::Printf(TEXT("Cross_%02d_%s.png"),PassId,UTF8_TO_TCHAR(HitCheck.train->mesh())));
    D.ProbePasses.Add(PassId);D.SettleFrames=0;return;
}
