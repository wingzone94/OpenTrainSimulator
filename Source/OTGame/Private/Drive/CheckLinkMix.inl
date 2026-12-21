// Replay the same lever edges against the mixer clock. The picture and
// the sound pass can run at different wall rates without resampling motion.
using namespace ot::game::linktest;
auto& L=D.Link;
if(D.TestTicks==1){
    if(LinkPair>=L.combinations){
        if(!L.startTask(LinkPair-L.combinations)){D.FinishTestAndExit(TEXT("soundmix_task_failed_report.json"));return;}
    }else{
        L.select();L.choose(0,LinkPair/3);L.choose(1,LinkPair%3);
    }
}
if(L.selecting() && AudioAt>=double(readyFrame-firstFrame)/30.)L.start();
const bool WasJoined=L.ended();
const int Goal=FMath::Clamp(FMath::RoundToInt(float(AudioAt*60.))-2*(powerFrame-firstFrame),0,steps);
while(L.driving() && L.motion.ticks<Goal){
    const int Edge=command(L.motion.ticks);
    L.drive(ot::sim::kFixedDt,Edge>0,Edge<0);
}
const bool Contact=!WasJoined && L.ended() && L.motion.gap==0;
const auto Current=L.lever.selected;
AudioMix.CouplingTick(L,D.Generation,float(Current.power),float(Current.brake),Contact,false);
if(Contact){
    D.CheckIndex=L.joinedCars() && L.motion.ticks==steps?2:1;
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"link_sound\",\"cue\":\"%s\",\"plays\":%d}"),
        UTF8_TO_TCHAR(ot::game::LinkSound::cue(L,L.motion.failed()).c_str()),AudioMix.LinkPlays));
}
if(Contact || D.TestTicks%5==0)
    D.EventLogJson.Add(FString::Printf(TEXT("{\"event\":\"link_mix\",\"s\":%.5f,\"tick\":%d,\"notch\":%d,\"channels\":%d,\"contact\":%d}"),
             AudioAt,L.motion.ticks,L.lever.notch,AudioMix.Playing(),int(Contact)));
if(AudioAt>=12.4)FinishMix();
return;
