namespace Sunwell
{
void RelicEffects(FPaint& Body,FPaint& Glow,FPaint& M,const FBellJourney& J,const FSunTrial& R,
                  V Feet,double Age,double Yaw)
{
    using namespace FX;
    const V Right=FRotator(0,Yaw+90.,0).Vector(),Front=FRotator(0,Yaw,0).Vector();
    const V Foot=Valley::Unreal(Feet);
    auto Wisp=[&](V P,C Tint,double R0,double A)
    {
        Halo(M,P,Right*R0,Z*R0,Fade(Tint,.64*A));
        Halo(M,P,Right*(R0*.18),Z*(R0*.71),Fade(Pearl,A));
    };
    auto HaloRing=[&](V P,V Axis,V Up,double Radius,C Tint,double Strength)
    {
        Stroke(M,Thread,44,[&](double U)
        {
            const double Angle=U*Circle+Age*.48;
            const V N=Axis*cos(Angle)+Up*sin(Angle);
            return FStroke{P+N*Radius,N*(5.+Radius*.036),Fade(Tint,Strength),U*3.};
        });
    };
    if(!R.Active())
    {
        if(J.Burst>0)
        {
            const V D=Valley::Unreal({J.Wind.X,J.Wind.Y,0}).GetSafeNormal();
            const V Side=V::CrossProduct(Z,D);
            for(int I:{-1,1})Stroke(M,Thread,18,[&](double S)
            {
                const double Wave=sin(Circle*S+Age*11.);
                const V P=Foot-D*(S*265)+Z*(28.+65*S+I*Wave*12)+Side*(I*(19.+27*S));
                return FStroke{P,Z*(7+16*S),Fade(I==1?Mist:Sunlight,sin(S*UE_DOUBLE_PI)*sin(J.Burst/.26*UE_DOUBLE_PI)),S*2};
            });
        }
        for(int I=0;I<4&&!J.Running();++I)
        {
            if(!I&&J.Has(4))continue;
            const V P=Valley::Unreal(J.Shrine(I));
            if(FVector::Dist2D(P,Foot)>(I?3600:1480))continue;
            const bool Lit=I&&(J.Lamps&(1<<(I-1)));
            const C Color=Lit||!I?Sunlight:Mist;
            V Center=P+Z*(I?125.:112.+7.*sin(2.4*Age));
            const double Bloom=I?0.:Valley::Ease(.04,.92,J.Unfurl);
            const double Size=I?25.:20.-15.*Bloom;
            Center.Z-=Bloom*86.;
            Body.Anchor=Center;
            if(I)
            {
                Body.Rod(P-Z*51,P+Z*85,5,Bronze,8);
                for(int Side=0;Side<6;++Side)
                {
                    const double A=Side*Circle/6.;
                    const V D=X*cos(A)+Y*sin(A);
                    const V Across=V::CrossProduct(Z,D);
                    Body.Form(P+Z*55,Center+D*36-Z*4,Across,12,4,Brass);
                    Body.Form(P-Z*8,P+D*28+Z*64,Across,15,7,Bronze);
                }
            }
            if(!I)
            {
                // Light opens into a crown of petals around the spirit.
                for(int K=0;K<9;++K)
                {
                    const double A=Circle*K/9.+.22*Age;
                    const V Out=X*cos(A)+Y*sin(A);
                    const V Side=V::CrossProduct(Z,Out);
                    const V Tip=Center+Out*(13.+49.*Bloom)+Z*(34.-29.*Bloom+4.*sin(2.*Age+K));
                    Glow.Form(Center-Z*16+Out*8,Tip,Side,3.5+5.*Bloom,1.1,Color,{.06,1,.01,.44},4);
                    Wisp(Tip,Color,6.,.57);
                }
            }
            for(int Side=0;Side<3;++Side)
            {
                const double A=Age*.82+Circle*Side/3.;
                const V D=(X*cos(A)+Y*sin(A))*.68+Z*.73;
                Glow.Arc(Center,V::CrossProduct(D,Z).GetSafeNormal(),D,Size+7,1.6,Color,Age*1.6+Side,3.47,25);
                Glow.Star(Center+D*(Size+9.),3.7,Color);
            }
            Glow.Form(Center-Z*Size,Center+Z*Size,Right,7,7,Color,{.01,1,.01,.38},6);
            Wisp(Center,Color,Size*2.2,.94);
            HaloRing(P+Z*5,X,Y,56+6*sin(Age*2.),Color,.76);
            for(int N=0;N<14;++N)
            {
                const double T=fmod(N*.618+Age*.43,1.),A=N*1.37+T*2.;
                Wisp(Center+(X*cos(A)+Y*sin(A))*(16+T*43)+Z*(T*132.-55.),Color,7.,sin(T*UE_DOUBLE_PI));
            }
        }
        // The course follows the same ridge spline as the actual footing.
        for(int K=0;K<(J.Running()?3:1);++K)
        {
            const int Index=J.Gate+1+K;
            if(Index>J.Gates)break;
            V Origin=Valley::Unreal(J.GateAt(Index));
            if(!J.Running()&&(Feet.Y<26.||FVector::Dist2D(Foot,Origin)>2100))continue;
            const V Axis=(Valley::Unreal(J.GateAt(Index+1)-J.GateAt(Index-1))).GetSafeNormal2D();
            const V Side=V::CrossProduct(Z,Axis);
            const bool Flag=!J.Running();
            if(Flag)Origin+=Side*153;
            const V Center=Origin+Z*(Flag?164:111);
            const C Color=K?Mist:Sunlight;
            if(Flag)
            {
                Body.Rod(Origin-Z*69,Center+Z*64,4,Brass,8);
                for(int N=0;N<12;++N)
                {
                    auto Edge=[&](int A){return Center+Z*55+X*(A*7.)+Y*(sin(Age*3.-.54*A)*A*1.17)-Z*A;};
                    Glow.Quad(Edge(N),Edge(N+1),Edge(N)-Z*(45-N),Edge(N+1)-Z*(44-N),C(.02,.79,.68));
                }
                Wisp(Center+Z*69,Color,21,1.);
            }
            else
            {
                HaloRing(Center,Side,Z,158,Color,K?.4:1.);
                for(int Dir:{-1,1})
                {
                    Glow.Arc(Center,Side,Z,158.,3.,Color,Dir>0?0:UE_DOUBLE_PI,UE_DOUBLE_PI*.92,34);
                    Wisp(Center+Side*(Dir*158),Color,38.,1.);
                }
                Wisp(Center+Z*161,Color,39.,.88);
            }
        }
        return;
    }
    if(!R.Fighting()&&R.CastAge>.67)return;
    if(R.Elite()&&(R.MineTime<1.48||R.MineAge<.36))
    {
        const V P=Valley::Unreal(R.Ground(R.Mine))+Z*7;
        const double T=R.MineAge<.36?1.:1.-R.MineTime/1.48;
        const C Pink(1,.054,.38);
        HaloRing(P,X,Y,186,Pink,1.);
        Glow.Arc(P,X,Y,184,3.,Pink);
        HaloRing(P,X,Y,186*(1.-T),Pearl,1.);
        for(int I=0;I<14;++I)
        {
            const V N=X*cos(I*Circle/14)+Y*sin(I*Circle/14);
            const double Rise=R.MineAge<.36?sin(UE_DOUBLE_PI*R.MineAge/.36):0.;
            Wisp(P+N*(143.+30*cos(I+Age*5.))+Z*(Rise*181),Pink,14+36*Rise,.83);
        }
    }
    if(R.bArmored||R.BreakAge<.52)
    {
        const double Break=R.bArmored?0.:R.BreakAge/.52;
        const V Core=Valley::Unreal(R.Ground(R.Enemy))+Z*(R.Altitude*100.+(R.Stage==2?133.:98.));
        const C Armor=R.Stage==0?Sunlight:R.Stage==1?Mist:Rose;
        for(int I=0;I<6;++I)
        {
            const double A=Age*1.3+I*Circle/6.;
            const V Out=X*cos(A)+Y*sin(A);
            const V Point=Core+Out*((R.Stage==2?155.:107.)+Break*186.)+Z*(sin(Age*3.+I)*17+sin(Break*UE_DOUBLE_PI)*71);
            const V Up=Z*(1.-Break);
            Glow.Form(Point-Up*21,Point+Up*21,V::CrossProduct(Z,Out),9*(1.-Break),6*(1.-Break),Armor,{.01,1,.01,.64},5);
            Wisp(Point,Armor,19,1.-Break);
        }
    }
    const V Chest=Foot+Z*(104.+R.Air.Height*100.);
    const bool Ward=R.Barrier>0;
    const double T=FMath::Clamp(double(FMath::Min(R.CastAge,R.WardAge))/.66,0.,1.);
    if(Ward||R.WardAge<.66)
    {
        const double Breaking=Ward?0.:T;
        for(int I=0;I<3;++I)
        {
            const double A=I*Circle/3+Age*1.8;
            const V N=Right*cos(A)+Front*sin(A);
            HaloRing(Chest,N,Z,101+79*Breaking,C(.74,.45,1.),.73*(1.-Breaking));
        }
    }
    if(T>=1.||Ward)return;
    const C Tint=R.WardAge<.66?C(.74,.45,1.):R.CastSpell==2?Rose:R.CastSpell==1?Mist:Sunlight;
    const V A=Valley::Unreal(R.Ground(R.CastFrom,true))+Z*112;
    const V B=Valley::Unreal(R.Ground(R.Enemy))+Z*(100.*R.Altitude+(R.Stage==3?204.:116.));
    const double FadeOut=1.-Ease(.31,1.,T);
    const bool Inhale=R.CastSpell==2&&R.WardAge>=.66;
    for(int I=0;I<3;++I)Stroke(M,Thread,34,[&](double U)
    {
        const double Turn=U*9.+I*Circle/3.+T*6.;
        const V Spiral=Right*cos(Turn)+Z*sin(Turn);
        const double Width=sin(UE_DOUBLE_PI*U);
        const V P=FMath::Lerp(A,B,U)+Spiral*Width*(26.+47*T);
        return FStroke{P,Spiral*(17.-T*11.),Fade(I?Tint:Pearl,Width*FadeOut),U*3.+(Inhale?T:-T)};
    });
    Wisp(Inhale?Chest:B,Tint,122.*(1.+T),FadeOut);
    HaloRing(Inhale?Chest:B,Right,Z,34.+T*163.,Tint,FadeOut);
    for(int N=0;N<12;++N)
    {
        const V D=Right*cos(N*2.4)+Z*sin(N*2.4);
        Wisp((Inhale?Chest:B)+D*(31.+T*(102.+38*sin(N*3.))),Tint,14.,FadeOut);
    }
}
}
