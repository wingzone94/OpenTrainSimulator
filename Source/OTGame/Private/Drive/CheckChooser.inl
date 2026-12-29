// Isolated title-to-cab exercise. Give every change to SelectDeparture and
// DriveMenu through a key edge. Do not set a selection or a timetable directly.
D.ScriptKey=EKeys::Invalid;
int TargetTrip=ot::game::hapi::Rapid;
FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),TargetTrip);
if(!D.DeparturesLoaded || TargetTrip<0 || TargetTrip>ot::game::expansion::Last){
    D.FinishTestAndExit(TEXT("chooser_start_failed_report.json"));return;
}
// Every step comes from the live screen and goes in as a key edge.
auto MenuKey=[&](int Slot){
    using ot::game::MenuStep;
    switch(ot::game::menuStep(D.Home,Slot)){
        case MenuStep::Up:return EKeys::Up;case MenuStep::Down:return EKeys::Down;
        case MenuStep::Left:return EKeys::Left;case MenuStep::Right:return EKeys::Right;
        default:return EKeys::Invalid;
    }
};
// The cab is not reached until the train stands at the chosen station.
if(D.Home.active() && D.Travel.busy()){
    if(D.Travel.progress()>.2 && !D.PassIndex){D.PassIndex=1;RequestShot(TEXT("05_preparing.png"));}
    // Frames go on counting, so that a real stall still shows.
    if(!D.CheckHold)D.CheckHoldFrom=Now;
    // Do not return here: the menu below does the travelling.
    if(++D.CheckHold>3000){D.FinishTestAndExit(TEXT("chooser_travel_failed_report.json"));return;}
}else{
if(D.CheckHold>0 && D.CheckHoldFrom>0.){
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"travelled\",\"frames\":%d,\"s\":%.3f}"),D.CheckHold,Now-D.CheckHoldFrom));
    D.CheckHoldFrom=0.;D.PassIndex=0;
}
const int Tick=D.TestTicks-D.CheckHold-D.ChooserMoves;
int StartCall=0;
FParse::Value(FCommandLine::Get(),TEXT("OTFrom="),StartCall);
int TargetWeather=0;
FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),TargetWeather);
const auto TargetSky=ot::weather::fromId(TargetWeather);
auto MenuShot=[&](const TCHAR* FileName){
    const bool OpenTrip=D.Home.routes() && D.DeparturesLoaded;
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"chooser\",\"screen\":\"%s\",\"selection\":%d,\"field\":%d,\"list\":%d,\"index\":%d,\"paused\":%d,\"map\":%d,\"auto\":%d,\"channels\":%d}"),
        FileName,OpenTrip?D.Home.current().slot:-1,int(D.Home.pane),D.Home.area,D.Index,int(D.PauseOpen),D.MapRow,
        int(D.Run->automatic()),D.World.Audio.Playing()));
    if(OpenTrip){
        const auto& Trip=D.Home.current();
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"choiceText\",\"class\":\"%s\",\"destination\":\"%s\",\"weather\":\"%s\"}"),
            UTF8_TO_TCHAR(Trip.kind()),UTF8_TO_TCHAR(Trip.destination()),UTF8_TO_TCHAR(ot::weather::get(D.Home.forecast).label)));
    }
    if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))
        RequestShot(*FString::Printf(TEXT("%s.png"),FileName));
};
const int ListTick=Tick<=35?Tick:Tick<=41?35:Tick-6;
const int ChooserTick=ListTick<56?ListTick:ListTick<59?0:ListTick-3;
if(ChooserTick>=26 && ChooserTick<=54 && D.Home.routes())D.ScriptKey=MenuKey(TargetTrip);
const bool PracticeTest=FParse::Param(FCommandLine::Get(),TEXT("OTTaskPractice"));
const bool OnRunTest=FParse::Param(FCommandLine::Get(),TEXT("OTTaskStop"));
const int TaskId=ot::game::UnoCoupling::task(D.Home.services[D.Home.rowFor(TargetTrip)].serviceId);
const int FirstTask=PracticeTest?70:TaskId==0?83:106;
if((PracticeTest || OnRunTest) && ChooserTick>=FirstTask){
#include "CheckBranchTask.inl"
}else{
switch(ChooserTick){
case 8:MenuShot(TEXT("01_title"));break;
case 10:case 71:case 97:
    D.ScriptKey=EKeys::Enter;break;
case 22:MenuShot(TEXT("02_line"));break;
case 43:MenuShot(TEXT("03_class"));break;
case 0:if(ListTick==57)MenuShot(TEXT("04_train"));break;
case 57:case 58:case 59:case 60:case 61:if(D.Home.forecast!=TargetSky)D.ScriptKey=EKeys::W;break;
case 64:MenuShot(TEXT("04_weather"));break;
case 65:if(StartCall>0)D.ScriptKey=EKeys::Right;break;
case 66:
    if(StartCall>0 && D.Home.from<StartCall){
        // Follow the same alternating row direction as the station map.
        const auto StopsOnMap=D.Home.halts();
        const int ColumnsOnMap=ot::game::DepartureBoard::mapColumns(int(StopsOnMap.size()));
        int HereOnMap=0;
        while(HereOnMap<int(StopsOnMap.size()) && StopsOnMap[HereOnMap].call!=D.Home.from)++HereOnMap;
        if(HereOnMap==int(StopsOnMap.size()) || StartCall>D.Home.lastStart() || D.ChooserMoves>=StartCall ||
           D.Home.pane!=ot::game::DepartureBoard::Pane::Stations){
            D.FinishTestAndExit(TEXT("chooser_target_failed_report.json"));return;
        }
        D.ScriptKey=(HereOnMap/ColumnsOnMap)%2?EKeys::Left:EKeys::Right;
        ++D.ChooserMoves;
    }
    break;
case 69:MenuShot(TEXT("05_departure"));break;
case 83:
    MenuShot(TEXT("06_cab"));
    if(int(D.Run->state().currentSnapshot().callIndex)!=StartCall){
        D.FinishTestAndExit(TEXT("chooser_station_failed_report.json"));return;
    }
    if(D.PauseOpen || D.Home.active() || D.Weather!=TargetSky || D.Index!=TargetTrip || D.Departure.pending() ||
       !D.Run->state().currentSnapshot().tick){
        D.FinishTestAndExit(TEXT("chooser_entry_failed_report.json"));return;
    }
    break;
case 84:D.ScriptKey=EKeys::D;break;
case 94:MenuShot(TEXT("07_automatic"));break;
case 100:MenuShot(TEXT("08_pause"));D.CheckIndex=int(D.PauseOpen);break;
case 101:D.ScriptKey=EKeys::M;break;
case 105:MenuShot(TEXT("09_map"));D.PassIndex=int(D.MapRow>=0);break;
case 107:case 109:
    if(!D.PauseOpen || (ChooserTick==107 && D.MapRow<0)){
        D.FinishTestAndExit(TEXT("chooser_navigation_failed_report.json"));return;
    }
    D.ScriptKey=EKeys::Escape;break;
case 115:MenuShot(TEXT("10_resume"));break;
case 119:{
    const bool ValidTrip=!D.Home.active() && D.Index==TargetTrip && D.Run->automatic() && !D.PauseOpen &&
        D.MapRow<0 && D.CheckIndex && D.PassIndex && !D.World.Audio.Missing && !D.World.Fleet.Missing;
    D.FinishTestAndExit(ValidTrip?TEXT("chooser_report.json"):TEXT("chooser_failed_report.json"));return;
}
default:break;
}
}
} // the train is ready
