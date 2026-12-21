// Isolated title-to-cab exercise. Give every change to SelectDeparture and
// DriveMenu through a key edge. Do not set a selection or a timetable directly.
D.ScriptKey=EKeys::Invalid;
int TargetTrip=ot::game::hapi::Rapid;
FParse::Value(FCommandLine::Get(),TEXT("OTRoute="),TargetTrip);
if(!D.DeparturesLoaded || TargetTrip<0 || TargetTrip>ot::game::expansion::Last){
    D.FinishTestAndExit(TEXT("chooser_start_failed_report.json"));return;
}
// Only the copy is used as an oracle. All changes to the live list go
// through the exact same cursor motion and confirmation as the player's.
auto TargetChoice=D.Home;
TargetChoice.selection=TargetChoice.rowFor(TargetTrip);
auto MoveToward=[&](int field){
    if(D.Home.open!=field)return;
    const int n=D.Home.options(field);
    const int delta=(n+TargetChoice.value(field)-D.Home.option)%n;
    if(delta)D.ScriptKey=delta*2>n?EKeys::Up:EKeys::Down;
};
TargetChoice.byRoute=true;
int TargetWeather=0;
FParse::Value(FCommandLine::Get(),TEXT("OTWeather="),TargetWeather);
TargetChoice.forecast=ot::weather::fromId(TargetWeather);
auto MenuShot=[&](const TCHAR* FileName){
    const bool OpenTrip=D.Home.routes() && D.DeparturesLoaded;
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"chooser\",\"screen\":\"%s\",\"selection\":%d,\"field\":%d,\"list\":%d,\"index\":%d,\"paused\":%d,\"map\":%d,\"auto\":%d,\"channels\":%d}"),
        FileName,OpenTrip?D.Home.current().slot:-1,D.Home.field,D.Home.open,D.Index,int(D.PauseOpen),D.MapRow,
        int(D.Run->automatic()),D.World.Audio.Playing()));
    if(OpenTrip){
        const auto& Trip=D.Home.current();
        D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"choiceText\",\"class\":\"%s\",\"destination\":\"%s\",\"weather\":\"%s\"}"),
            UTF8_TO_TCHAR(Trip.kind()),UTF8_TO_TCHAR(Trip.destination()),UTF8_TO_TCHAR(ot::weather::get(D.Home.forecast).label)));
    }
    if(!FParse::Param(FCommandLine::Get(),TEXT("OTNoPhotos")))
        RequestShot(*FString::Printf(TEXT("%s.png"),FileName));
};
// Cursor input can wrap in either direction. The longest list is the JR
// timetable, including newly added airport and Abiko services.
const int ListTick=D.TestTicks<=35?D.TestTicks:D.TestTicks<=41?35:D.TestTicks-6;
const int ChooserTick=ListTick<56?ListTick:ListTick<59?0:ListTick-3;
if(ChooserTick>=26 && ChooserTick<=47)MoveToward(1);
const bool PracticeTest=FParse::Param(FCommandLine::Get(),TEXT("OTTaskPractice"));
const bool OnRunTest=FParse::Param(FCommandLine::Get(),TEXT("OTTaskStop"));
const int TaskId=ot::game::UnoCoupling::task(TargetChoice.current().serviceId);
const int FirstTask=PracticeTest?70:TaskId==0?83:106;
if((PracticeTest || OnRunTest) && ChooserTick>=FirstTask){
#include "CheckBranchTask.inl"
}else{
switch(ChooserTick){
case 8:MenuShot(TEXT("01_title"));break;
case 10:case 24:case 50:case 60:case 65:case 71:case 97:
    D.ScriptKey=EKeys::Enter;break;
case 13:case 14:case 15:case 16:case 17:case 18:case 19:case 20:MoveToward(0);break;
case 22:MenuShot(TEXT("02_line"));break;
case 43:MenuShot(TEXT("03_class"));break;
case 0:if(ListTick==57)MenuShot(TEXT("04_train"));break;
case 61:case 62:MoveToward(TargetChoice.weatherField());break;
case 64:MenuShot(TEXT("04_weather"));break;
case 67:D.ScriptKey=EKeys::Down;break;
case 69:MenuShot(TEXT("05_departure"));break;
case 83:
    MenuShot(TEXT("06_cab"));
    if(D.PauseOpen || D.Home.active() || D.Weather!=TargetChoice.forecast || D.Index!=TargetTrip || D.Departure.pending() ||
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
