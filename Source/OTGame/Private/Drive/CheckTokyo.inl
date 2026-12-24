        // Photographic function check. Advance every physics tick and settle
        // the asynchronous train meshes at the five independent encounters.
        if (D.TestMode==TEXT("tokyo")) {
            using namespace ot::sim;
            D.World.Quiet=true;
            D.ScriptKey=EKeys::Invalid;
            // Exercise the same departure drop-down as the player. Retain
            // selection.png and the exact Zushi origin of earlier reports.
            const bool TokyoPhotos=!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos"));
            auto MenuKey=[&](int Slot){
                using ot::game::MenuStep;
                switch(ot::game::menuStep(D.Home,Slot)){
                    case MenuStep::Up:return EKeys::Up;case MenuStep::Down:return EKeys::Down;
                    case MenuStep::Left:return EKeys::Left;case MenuStep::Right:return EKeys::Right;
                    default:return EKeys::Invalid;
                }
            };
            if(D.TestTicks<=40){
                switch(D.TestTicks){
                case 1:{
                    D.OpenTitle(false);
                    int TokyoTime=1,TokyoWeather=0;
                    FParse::Value(FCommandLine::Get(),TEXT("OTTime="),TokyoTime);
                    FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),TokyoWeather);
                    D.TimeOfDay=EOTTimeOfDay(FMath::Clamp(TokyoTime,0,3));
                    D.Weather=ot::weather::fromId(TokyoWeather);
                    D.World.ApplyEnvironment(D.TimeOfDay,D.Weather);
                    D.CheckIndex=D.SettleFrames=0;
                    break;
                }
                case 10:case 40:D.ScriptKey=EKeys::Enter;break;
                case 38:if(TokyoPhotos)RequestShot(TEXT("selection.png"));break;
                default:
                    if(D.TestTicks>=14 && D.TestTicks<=36 && D.DeparturesLoaded && D.Home.routes())
                        D.ScriptKey=MenuKey(ot::game::TokyoSlot);
                    break;
                }
            }else{
                if (D.Home.active() || D.Index!=ot::game::TokyoSlot || D.TestTicks>630) {
                    D.FinishTestAndExit(TEXT("tokyo_failed_report.json"));return;
                }
                const auto& S=D.Run->state().currentSnapshot();
                const double At[]={0.,14130.,15720.,16860.,18760.,18832.,19104.,19496.,19960.,26500.};
                const TCHAR* Names[]={TEXT("zushi"),TEXT("keikyu"),TEXT("tsurumi"),TEXT("shinkawasaki"),
                    TEXT("e233"),TEXT("n700a"),TEXT("n700s"),TEXT("parallel"),TEXT("nishioi"),TEXT("tokyo")};
                if (D.CheckIndex==int(UE_ARRAY_COUNT(At))) {
                    D.FinishTestAndExit(TEXT("tokyo_report.json"));return;
                }
                if (!D.Run->automatic() && S.phase!=RunPhase::Completed)D.Run->setAutomatic(true);
                bool Arrived=false;
                const double TokyoStepStart=FPlatformTime::Seconds();
                for(int n=0;n<3200;++n) {
                    if(n && n%64==0 && FPlatformTime::Seconds()-TokyoStepStart>.019)break;
                    Arrived=S.phase==RunPhase::Completed || S.pathM>=At[D.CheckIndex];
                    if (Arrived)break;
                    if (S.phase==RunPhase::Failed || D.Run->advance(kFixedDt,{})!=1) {
                        D.FinishTestAndExit(TEXT("tokyo_failed_report.json"));return;
                    }
                }
                if (!Arrived)return;
                D.World.Update(Camera,D.Run->state(),D.Run->pack().get(),D.Generation,0,-1,D.Angle,D.Radius);
                const int Want[]={-1,18,17,16,16,15,14,16,-1,-1};
                const auto& W=D.World;
                const int Expected=Want[D.CheckIndex];
                const int Id=D.CheckIndex==1 || D.CheckIndex==5?W.FastLine.Current.family:
                    D.CheckIndex==2 || D.CheckIndex==6?W.CrossLine.Current.family:W.CityLine.Current.family;
                if (++D.SettleFrames<5 || (Expected>=0 && Id!=Expected && D.SettleFrames<45))return;
                D.EventLogJson.Add(FString::Printf(
                    TEXT("{\"event\":\"tokyo\",\"scene\":\"%s\",\"m\":%.3f,\"fast\":%d,\"local\":%d,\"cross\":%d,\"missing\":%d,\"page\":%d}"),
                    Names[D.CheckIndex],S.pathM,W.FastLine.Current.family,W.CityLine.Current.family,W.CrossLine.Current.family,
                    W.FastLine.Missing+W.CityLine.Missing+W.CrossLine.Missing,W.Fleet.HeadboardPage));
                if(TokyoPhotos)RequestShot(*FString::Printf(TEXT("%s.png"),Names[D.CheckIndex]));
                D.SettleFrames=0;
                ++D.CheckIndex;
                return;
            }
        }
