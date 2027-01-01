    if(Link){
        const float Gap=100.f*float(Link->motion.metres());
        if(Link->view==ot::game::UnoCoupling::View::Front && !Link->selecting()){
            if(!Link->cab){
                // Look through the leading cab along the centre line. Keep the
                // entire oncoming face in frame right through contact.
                Eye=FVector(-Gap-771.f,0.f,Rz+198.f);
                Aim=FVector(0.f,0.f,Rz+150.f);
                Fov=65.f;
            }else{
                // Match the helm offsets used for the 285 in driving mode.
                // Aim through the upper glass even at the moment of contact.
                const float ZShift=Link->atOkayama()?float(100.*ot::game::expansion::cabRise(Link->movingModel())):0.f;
                const float YShift=Link->atOkayama()?float(100.*ot::game::expansion::cabSide(Link->movingModel())):0.f;
                Eye=FVector(-Gap-168.f,-82.f+YShift,Rz+261.f+ZShift);
                Aim=FVector(42.f,-43.f+YShift,Rz+221.f+ZShift);
                Fov=76.f;
            }
        }else{
            // Orbit continuously as the gap closes. The final approach is
            // perpendicular to the drawbars, centred on their common plane.
            const float U=FMath::Clamp((Gap-95.f)/705.f,0.f,1.f);
            const float Sweep=U*U*(3.f-2.f*U);
            const float Mid=-.5f*Gap;
            Eye=FVector(Mid+642.f*Sweep,-912.f-322.f*Sweep,Rz+152.f+137.f*Sweep);
            Aim=FVector(Mid-115.f*Sweep,0,Rz+(Link->selecting()?108.f:137.f)+24.f*Sweep);
            Fov=61.f+8.f*Sweep;
            if(Link->atYokokawa()){
                // A walled side platform stands left of this road. Watch from
                // its back edge, above the slab, instead of behind the wall.
                Eye.Y=-655.f;Eye.Z=Rz+268.f+30.f*Sweep;
                Aim.Z=Rz+118.f;Fov=80.f+3.f*Sweep;
            }
            if(Link->hasPassage()){
                const float Slide=FMath::SmoothStep(0.f,.59f,float(Link->finishSeconds));
                Eye.Y+=Slide*339.f;Eye.Z+=Slide*38.f;
                Aim.Z+=Slide*48.f;
                Fov-=Slide*4.f;
            }
        }
    }
