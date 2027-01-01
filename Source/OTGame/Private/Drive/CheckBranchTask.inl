// Go through the actual timetable or the stop. To arrive at Gotemba,
// page down nine stations from Shimo-Soga and confirm the map twice.
const auto& Live=D.Run->state().currentSnapshot();
auto FailTask=[&](){
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"task_failure\",\"frame\":%d,\"step\":%d,\"row\":%d,\"site\":%d,\"index\":%d,\"active\":%d}"),
        ChooserTick,D.TaskFrame,D.MapRow,D.StationTask(),D.Index,int(D.Link.active())));
    D.FinishTestAndExit(TEXT("task_failed_report.json"));
};
if(TaskId<0 || ChooserTick>510 || D.MapError){FailTask();return;}
if(!PracticeTest && TaskId==1 && D.TaskFrame==0 &&
   (ChooserTick<=108 || D.Travel.busy() || D.MapRow>=0)){
    if(ChooserTick==106)D.ScriptKey=EKeys::PageDown;
    if(ChooserTick==107 || ChooserTick==108){
        if(D.MapRow!=10){FailTask();return;}
        D.ScriptKey=EKeys::Enter;
    }
}else{
    using Exercise=ot::game::UnoCoupling;
    const auto& Task=D.Link;
    const int F=D.TaskFrame++;
    if(!F){
        if(PracticeTest?(!D.Home.routes() || D.Home.current().slot!=TargetTrip):
            (D.StationTask()!=TaskId || TargetTrip!=D.Index)){FailTask();return;}
        if(PracticeTest && TaskId==Exercise::okayama){
            if(!D.World.Fleet.DetailPreview || !D.World.PreviewPractice ||
               FMath::Abs(D.World.Fleet.PreviewNoseCm-1083.5f)>.1f ||
               D.World.Fleet.PreviewRoofCm<300.f){FailTask();return;}
            MenuShot(TEXT("10_okayama_preview"));
        }
        D.TaskBaseTick=Live.tick;
        D.ScriptKey=EKeys::J;
    }else if(F<=116){
        if(!D.Yard || Task.event!=TaskId || D.TaskBaseTick!=Live.tick || Task.pair()!=Exercise::combinations+TaskId ||
           D.World.Fleet.Missing || D.World.Waiting.Missing || D.World.Audio.Missing){FailTask();return;}
        if(F==6)MenuShot(TEXT("11_task_ready"));
        if(F==7)D.ScriptKey=EKeys::V;
        if(F>=10 && F<106){
            const int t=(F-10)*6;
            if(Task.motion.ticks!=t){FailTask();return;}
            const int Move=ot::game::linktest::command(t);
            if(Move)D.ScriptKey=Move>0?EKeys::Up:EKeys::Down;
        }
        if(F==91)MenuShot(TEXT("12_task_side"));
        if(F==109){
            if(!Task.ended() || Task.joinedCars()!=Exercise::cars(Task.movingModel())+Exercise::cars(Task.waitingModel()) || Task.motion.score()!=96 || Task.hasPassage()!=Task.atOkayama()){FailTask();return;}
            MenuShot(TEXT("13_task_result"));
            D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"branch_link\",\"site\":%d,\"from_menu\":%d,\"cars\":%d,\"score\":%d,\"station_m\":%.1f,\"held_tick\":%llu}"),
                TaskId,int(PracticeTest),Task.joinedCars(),Task.motion.score(),Exercise::tasks[TaskId].m,static_cast<unsigned long long>(Live.tick)));
        }
        if(F==116)D.ScriptKey=EKeys::Escape;
    }else{
        if(Task.active() || D.Yard || (F==117 && D.TaskBaseTick!=Live.tick) ||
            (PracticeTest?(!D.Home.routes() || D.Home.current().slot!=TargetTrip):(D.Home.active() || D.Index!=TargetTrip))){
            FailTask();return;
        }
        if(F==122)MenuShot(TEXT("14_task_return"));
        if(F==127){
            if(!PracticeTest && Live.tick==D.TaskBaseTick){FailTask();return;}
            D.FinishTestAndExit(TEXT("chooser_report.json"));return;
        }
    }
}
