    if (D.Startup.active()) {
        const auto& Prep=D.Startup;
        const float X=Width*.5f-359.f,Y=Height*.5f-142.f;
        Rect(0,0,Width,Height,FLinearColor(.004f,.012f,.024f,1.f));
        Rect(X,Y,32.f,4.f,Teal);
        Label(TEXT("OPENTRAIN    /    SIMULATOR"),X,Y+19,Teal,1.23f);
        Label(TEXT("運転を準備しています"),X-2,Y+54,Paper,2.86f);
        using Stage=ot::startup::Preparation;
        const TCHAR* Current[]={TEXT("車両の初回描画"),TEXT("線路と沿線の初回描画"),
            TEXT("雨天の初回描画"),TEXT("発車メニューの準備"),TEXT("描画処理の準備")};
        Label(Current[int(Prep.stage)],X,Y+151,Paper,1.47f);
        Label(FString::Printf(TEXT("%d  /  %d"),Prep.completed(),Stage::Steps),X+668.f,Y+154,Muted,1.2f);
        for(int i=0;i<Stage::Steps;++i)
            Rect(X+182*i,Y+195,171,5,(Prep.mask&(1<<i))?Teal:Muted*.24f);
        Label(FPlatformProperties::RequiresCookedData()?TEXT("シェーダー   パッケージ収録済み"):
            TEXT("シェーダー   開発環境"),X,Y+234,Muted,1.18f);
        Label(Prep.queue?FString::Printf(TEXT("PSO   残り %u 件"),Prep.queue):
            D.CacheEnabled?TEXT("PSO   待機なし"):TEXT("PSO   キャッシュ無効"),X+535.f,Y+234,Muted,1.18f);
        return;
    }
