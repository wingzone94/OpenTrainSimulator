    // Standard double-ended HK100, not the single-cab Yumezora.
    // Reference dimensions in metres: hokuhoku.co.jp/img/hk100/zu1-dai.gif.
    // The 20 m shell is centred between the couplers (20.5 m pitch).
    void hkSide(double a,double b,double s,bool cab){
        const double y=s*width;
        if(cab){
            // Separate crew door and narrow droplight. Neither is a passenger portal.
            const double x=(a+b)*.5;
            shell(a,x-.23,s,1.04,3.34);shell(x+.23,b,s,1.04,3.34);
            shell(x-.23,x+.23,s,1.04,1.86);shell(x-.23,x+.23,s,2.91,3.34);
            plane(Pane,{x,y-.014*s,2.385},Ax*.23,Az*.525,Ay*s);
            for(double sign:{-1.,1.}){
                box(Seal,x+sign*.23,y,2.385,.026,.025,1.065);
                box(Metal,x+sign*.36,y,2.095,.021,.026,2.03);
                rod(Metal,{x+sign*.42,y+.044*s,1.27},{x+sign*.42,y+.044*s,2.14},.014);
                box(Metal,x,y,2.1+sign*1.015,.73,.025,.022);
            }
            return;
        }
        // Eight fixed panes. Each 1.08 m opening is separated from its
        // neighbour by 410 mm of white bodywork, with no centre mullion.
        constexpr double z0=1.91,z1=2.91;
        shell(a,b,s,1.04,z0);shell(a,b,s,z1,3.34);
        double start=a;
        for(int i=0;i<8;++i){
            const double x=(i-3.5)*1.49;
            shell(start,x-.54,s,z0,z1);
            start=x+.54;
            plane(Pane,{x,y-s*.012,2.41},Ax*.54,Az*.50,Ay*s);
            for(double h:{-1.,1.}){
                box(Seal,x+h*.54,y,2.41,.038,.034,.92);
                box(Seal,x,y,2.41+h*.50,1.,.034,.038);
                for(double k:{-1.,1.}){
                    const Pt corner={x+h*.54,y,2.41+k*.5};
                    triangle(Body,corner,corner-Ax*(h*.067),corner-Az*(k*.067),Ay*s,true);
                    rod(Seal,corner-Ax*(h*.059),corner-Az*(k*.059),.019,6);
                }
            }
            if(i==1 || i==6){
                box(Seat,x,s*1.04,1.55,2.72,.53,.16);
                box(Seat,x,s*1.28,1.89,2.72,.09,.61);
            }else if(i>=2 && i<=5){
                box(Seat,x,s*.86,1.56,.67,.83,.16);
                box(Seat,x+(i%2?.36:-.36),s*.86,1.94,.12,.84,.79);
            }
        }
        shell(start,b,s,z0,z1);
        box(Seal,s*4.24,y,3.10,.64,.038,.186);
    }

    void hkFace(double d,bool head,bool tail){
        const Pt outward=Ax*d;
        const double x=half-.25;
        // Narrow chamfer at the body corner. Height varies across the
        // windscreen brow, while its lower edge stays horizontal.
        auto face=[&](double y,double z){
            return Pt{d*(x-.14*std::max(0.,(std::abs(y)-1.265)/.135)),y,z};
        };
        auto panel=[&](Finish mat,double l,double r,double z,double top){
            quad(mat,face(l,z),face(r,z),face(r,top),face(l,top),outward,mat!=Pane);
        };
        for(double s:{-1.,1.}){
            const double edge[]={.32,.50,1.265,1.4};
            for(int i=0;i<3;++i){
                const double l=s*edge[i],r=s*edge[i+1];
                panel(Body,l,r,.97,1.16);panel(Stripe,l,r,1.16,1.415);
                panel(Body,l,r,1.415,1.64);panel(Stripe,l,r,1.64,1.773);
                panel(Body,l,r,1.773,1.87);
                if(i!=1){panel(Body,l,r,1.87,3.34);continue;}
                panel(Seal,l,r,1.87,2.025);
                panel(Pane,l,r,2.025,3.04);
                panel(Seal,l,r,3.04,3.34);
                box(Seal,d*x,l,2.611,.043,.044,1.468);
                box(Seal,d*x,r,2.595,.037,.047,1.445);
                quad(Seal,face(l,3.338)+outward*.006,face(r,3.338)+outward*.006,
                     face(r,3.35)+outward*.006,face(l,3.447)+outward*.006,Az+outward);
                const Pt pivot=face(s*.94,1.91)+outward*.044;
                rod(Metal,pivot,face(s*.62,2.33)+outward*.044,.014,6);
                rod(Seal,face(s*.65,2.21)+outward*.066,face(s*.55,2.48)+outward*.066,.017,6);
            }
            for(int i=0;i<6;++i){
                const Pt a=shoulder((half-.39)*d,s,i),b=shoulder((half-.39)*d,s,i+1);
                const Pt c=face(a.y,a.z),e=face(b.y,b.z);
                quad(Body,a,b,e,c,Az);
                quad(Body,c,e,face(b.y,3.34),face(a.y,3.34),outward,true);
            }
            // Two rectangular tail light pockets on the thinner belt.
            box(Metal,d*(x+.026),s*1.026,1.676,.073,.28,.207);
            box(Seal,d*(x+.068),s*1.026,1.676,.028,.235,.161);
            box(tail?Tail:Iron,d*(x+.087),s*1.026,1.676,.014,.189,.122);
            // Recessed twin headlights in one housing above the gangway.
            box(Seal,d*(x+.021),s*.125,3.371,.09,.252,.223);
            box(head?Head:Metal,d*(x+.075),s*.116,3.375,.041,.177,.135);
            box(Body,d*(x+.025),s*.396,3.272,.06,.162,.18);
            box(Metal,d*(x+.063),s*.425,2.133,.127,.075,2.047);
            box(Seal,d*(x+.096),s*.37,2.133,.061,.043,1.995);
            rod(Metal,{d*(x+.111),s*.425,3.136},{d*(x+.111),s*.331,3.211},.032);
            box(Seal,d*(x+.04),s*.285,2.552,.033,.032,.804);
            box(Body,d*(x-.096),s*.978,.676,.168,.626,.602);
            box(Iron,d*(x-.136),s*.978,.382,.172,.623,.032);
            box(Seal,d*(x-.38),s*1.475,2.49,.073,.063,.275);
            rod(Metal,{d*(x-.41),s*1.394,2.63},{d*(x-.38),s*1.48,2.63},.015);
        }
        panel(Accent,-.32,.32,1.102,1.865);
        panel(Stripe,-.32,.32,1.865,2.15);
        panel(Pane,-.28,.28,2.15,2.956);
        for(double s:{-1.,1.})panel(Stripe,.28*s,.32*s,2.15,2.956);
        panel(Stripe,-.32,.32,2.956,3.195);panel(Body,-.32,.32,3.195,3.34);
        for(double z:{2.15,2.956})box(Seal,d*(x+.024),0,z,.053,.588,.048);
        for(double s:{-1.,1.})box(Stripe,d*(x+.011),s*.337,2.139,.045,.034,2.045);
        box(Metal,d*(x+.11),0,3.202,.081,.705,.067);
        box(Metal,d*(x+.11),0,1.112,.081,.871,.061);
        box(Metal,d*(x+.047),.269*d,2.014,.061,.125,.026);
        box(Accent,d*(x+.034),0,1.282,.087,.492,.251);
        // The indicator is above the non-driving windscreen.
        box(Seal,d*(x+.025),d*.875,3.147,.043,.713,.185);
    }
