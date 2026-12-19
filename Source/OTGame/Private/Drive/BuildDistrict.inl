                const bool KosugiSky=Main && Kosugi<100.f && Kosugi>=-1000.;
                const bool CBD=UrbanM>=24500. && UrbanM<26500.;
                const bool Bayside=UrbanM>=32200. && UrbanM<34000.;
                const bool TerminalWard=UrbanM>=59300.;
                for(int b=0;b<6;++b) {
                    const float X=41.667f+b*83.333f;
                    const float Local=float(Kosugi+X);
                    if(Main && FMath::Abs(Local-float(Span::center))<154.f)continue;
                    if(JR && FMath::Abs(float(Yoko+X-2350.))<72.f)continue;
                    const float Setback=(Side>0 && Main && Local>=389.f && Local<675.f)?94.f:62.f;
                    const int Offset=(b*11+Cell*5+Side*2+5)%9;
                    const bool Office=CBD || Bayside || TerminalWard || Offset<4;
                    const bool High=KosugiSky && Side<0 && Local<0.f && (b==1 || b==3 || b==5);
                    const float Y=Lateral(Setback+Rng.FRandRange(-1.6f,5.38f));
                    const float Rotate=Turn+float(Offset-4)*2.26f;
                    if(High) {
                        Place(TC_TamaTower,X,Y,-.127f,Rotate,.94f,.94f,.786f+.082f*Offset);
                    } else {
                        Place(Office?TC_TamaBlock:TC_TamaRow,X,Y,0,Rotate,1.06f,1.018f,
                            Office?(.711f+Offset*.093f):(1.26f-Offset*.052f));
                    }
                    if((CBD || Bayside) && (Side>0) && ((Cell*7+b)%4==0))
                        Place(TC_TamaTower,X+17.11f,Lateral(131.1f),0,Turn+11.f,1.4f,1.22f,.532f+Offset*.071f);
                    else if(Offset!=2)
                        Place((Offset%3)?TC_TamaBlock:TC_TamaRow,X+6.8f,Lateral(Setback+67.2f),
                            -.32f,Turn-3.7f,1.223f,1.246f,Office?1.14f+Offset*.187f:1.004f+Offset*.102f);
                }
