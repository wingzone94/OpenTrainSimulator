        // Keep the board on the car transform through cant and grade changes.
        // The stock font used by this component covers Latin capitals.
        if((First || Last) && RegionalKind!=ot::game::regional::Model::None &&
           !ot::game::regional::express(RegionalKind) && RegionalKind!=ot::game::regional::Model::Diesel52){
            const TCHAR* Label=nullptr;
            switch(RunRoute){
            case ex::Route::PilotQ0:Label=TEXT("SAIGATA");break;
            case ex::Route::PilotQ1:Label=TEXT("MUIKAMACHI");break;
            case ex::Route::PilotQ2:Label=TEXT("NAOETSU");break;
            case ex::Route::PilotQ3:Label=TEXT("ECHIGO-YUZAWA");break;
            case ex::Route::PilotQ6:case ex::Route::PilotQ9:Label=TEXT("MINAMI-OTARI");break;
            case ex::Route::PilotQ7:Label=TEXT("MATSUMOTO");break;
            case ex::Route::PilotQ8:Label=TEXT("ITOIGAWA");break;
            case ex::Route::PilotZG:Label=TEXT("KAMO");break;
            case ex::Route::PilotZH:Label=TEXT("KAMEYAMA");break;
            case ex::Route::PilotZM:Label=TEXT("NARA");break;
            case ex::Route::PilotZN:Label=TEXT("NAGOYA");break;
            case ex::Route::PilotZW:Label=TEXT("NAOETSU");break;
            case ex::Route::PilotZX:Label=TEXT("MAIBARA");break;
            default:break;
            }
            if(Label){
                auto& Mark=FrontMarks[First?0:1];
                if(!Mark.Text){
                    Mark.Text=NewObject<UTextRenderComponent>(Scene);
                    Mark.Text->SetupAttachment(Root);
                    Mark.Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Mark.Text->SetHorizontalAlignment(EHTA_Center);
                    Mark.Text->SetVerticalAlignment(EVRTA_TextCenter);
                    Mark.Text->SetCastShadow(false);
                    Mark.Text->SetCullDistance(7500.f);
                    Mark.Text->RegisterComponent();
                }
                Mark.Text->SetTextRenderColor(FColor(255,187,63));
                Mark.Text->SetText(FText::FromString(Label));
                const bool HokuLocal=RegionalKind==ot::game::regional::Model::HokuLocal;
                Mark.Text->SetWorldSize(HokuLocal?7.8f:10.3f);
                Mark.Text->SetXScale(.78f);
                Mark.Anchor=Attachments.Num()-1;
                const bool West=ot::game::regional::jnr(RegionalKind) || RegionalKind==ot::game::regional::Model::Kasuga75;
                // HK100 indicator sits beside its centre headlight pair.
                const float MarkSide=HokuLocal?87.5f:0.f;
                Mark.Offset=FTransform(FVector(Pitch*50.f-(HokuLocal?19.5f:West?12.7f:16.15f),MarkSide,HokuLocal?314.7f:West?310.8f:319.f));
                Mark.Text->SetRelativeTransform(Mark.Offset*T);
                Mark.Text->SetVisibility(true);
            }
        }
