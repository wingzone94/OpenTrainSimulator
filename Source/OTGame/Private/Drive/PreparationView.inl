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
        const TCHAR* Hints[]={TEXT("F7 で倍速にできます。停車駅の手前で、自動で等速に戻ります。"),
            TEXT("H で、キーボードとコントローラーの操作を確かめられます。"),
            TEXT("停車中は K で、発車の少し前まで進められます。"),
            TEXT("D で自動運転に切り替わります。力行や制動で手動に戻ります。"),
            TEXT("停止位置を過ぎても、R で合わせ直せます。")};
        constexpr int HintCount=int(UE_ARRAY_COUNT(Hints));
        // Each start opens with another one, and every step brings the next.
        static const int FirstHint=int(FPlatformTime::Cycles()%uint32(HintCount));
        Label(TEXT("ヒント"),X,Y+234,Teal,1.18f);
        Label(Hints[(FirstHint+Prep.completed())%HintCount],X+66.f,Y+234,Paper,1.18f);
        return;
    }
