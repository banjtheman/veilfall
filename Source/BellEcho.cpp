#include "BellEcho.h"
#include "Valley.h"

FBellReturn::EBeat FBellReturn::Step(FSunTrial& R,float Dt)
{
    if(!R.Active()||R.State==FSunTrial::EState::Arrival)
    {
        *this=FBellReturn();
        return EBeat::Quiet;
    }
    Age+=Dt;
    if(!R.Fighting())
    {
        Pending=false;
        if(R.State==FSunTrial::EState::Defeat)Age=2.f;
        return EBeat::Quiet;
    }
    const bool Direct=R.HitAge==0&&!R.bReturnHit&&!R.bEchoHit&&!R.bSpellHit;
    // A real swing or parry owns its contact frame, including its audio.
    if(Pending&&Age>=Delay&&R.HitAge>0)
    {
        Pending=false;
        const FVector2D Aim=Pivot-Strike, Offset=R.Enemy-Strike;
        Landed=R.CanCut()&&Offset.SizeSquared()<2.86*2.86&&
            FVector2D::DotProduct(Aim,Offset)>0.&&(!R.bField||R.Clear(Strike,R.Enemy));
        if(!Landed)return EBeat::Miss;
        R.Wound(Power,false,true);
        return EBeat::Hit;
    }
    if(!Direct||Showing()||(!First&&!R.bDownstrikeHit&&R.HitChain!=2))return EBeat::Quiet;

    // Turn a quarter circle around the contact. Try the other side at a
    // pillar or beach edge. Match this transform in the pose player.
    const FVector2D D=R.Player-R.Enemy;
    // Present the return on the open side of the right-shoulder camera.
    // Wing tips can span two metres. Place the repeat just outside them.
    const double Radius=FMath::Clamp(D.Size(),2.35,2.78);
    if(D.IsNearlyZero())return EBeat::Quiet;
    // The first spar borders a steep bank and two heron plinths. Keep
    // the replay on clear ground. Narrow its arc before switching sides.
    const bool Grove=R.Memory==0;
    constexpr double Turns[]={-90.,-67.,-49.,-112.,90.,67.,112.,49.};
    for(int I=0;I<(Grove?int(UE_ARRAY_COUNT(Turns)):2);++I)
    {
        const double Angle=Grove?Turns[I]:(I==0?-90.:90.);
        // The lake-to-Unreal coordinate swap reverses handedness.
        const FVector2D Spot=R.Enemy+D.GetSafeNormal().GetRotated(-Angle)*Radius;
        if(R.bField&&(!R.Clear(R.Enemy,Spot)||FMath::Abs(R.Ground(Spot,true).Z-R.Ground(R.Player,true).Z)>.82))continue;
        Strike=Spot;
        Pivot=R.Enemy;
        Turn=Angle;
        OriginalRadius=D.Size();
        First=false;
        Pending=true;
        Landed=false;
        Age=0.f;
        Plunge=R.bDownstrikeHit;
        Power=Plunge?32.f:R.HitChain==2?17.5f:11.f;
        if(R.Stage==2&&R.Move!=FSunTrial::EMove::Rest)Power*=.42f;
        return EBeat::Called;
    }
    return EBeat::Quiet;
}

void FBellHistory::Record(double T,const FTransform& Root,const TArray<FTransform>& Pose,
                          FVector Grip,FVector Blade,bool Contact)
{
    if(Count&&T-Ago(0).Time<1./40.&&!Contact)return;
    if(Frames.IsEmpty())Frames.SetNum(Capacity);
    FBellFrame& Key=Frames[Head];
    Key.Time=T;Key.Root=Root;Key.Grip=Grip;Key.Blade=Blade;Key.Pose=Pose;
    Count=FMath::Min(Count+1,Capacity);
    Head=(Head+1)%Capacity;
}

bool FBellHistory::Read(double T,FBellFrame& Out) const
{
    if(!Count||T<Ago(Count-1).Time)return false;
    int I=0;
    while(I+1<Count&&Ago(I+1).Time>T)++I;
    const FBellFrame& B=Ago(I);
    const FBellFrame& A=Ago(FMath::Min(I+1,Count-1));
    if(A.Pose.Num()!=B.Pose.Num())return false;
    const float K=FMath::Clamp((T-A.Time)/FMath::Max(.00001,B.Time-A.Time),0.,1.);
    Out.Root.Blend(A.Root,B.Root,K);
    Out.Time=T;
    Out.Grip=FMath::Lerp(A.Grip,B.Grip,K);
    Out.Blade=FMath::Lerp(A.Blade,B.Blade,K).GetSafeNormal();
    Out.Pose.SetNum(A.Pose.Num(),EAllowShrinking::No);
    for(int J=0;J<A.Pose.Num();++J)Out.Pose[J].Blend(A.Pose[J],B.Pose[J],K);
    return true;
}

FVector FBellGuide::Point(double Y) const
{
    // Walk the outside of the first bend so the Keeper can see the guide
    // over his right shoulder. Cross the gate on the stone, clear of the birds.
    const double Bias=.68+.78*Valley::Ease(14.,20.,Y);
    const double X=Valley::Path(Y)+(Returning?-1.:1.)*Bias*Valley::Ease(-2,2,Y);
    return FVector(X,Y,Valley::Footing(X,Y));
}

bool FBellGuide::Step(double Dt,FVector Feet,bool Back,bool Allowed)
{
    using Valley::Ease;
    const double Dir=Back?1.:-1., Goal=Back?33.:-2.65;
    const double Gap=(Goal-Feet.Y)*Dir;
    if(!Allowed||Gap<2.7||Gap>37.||FMath::Abs(Feet.X-Valley::Path(Feet.Y))>4.5)
    {
        *this=FBellGuide();
        return false;
    }
    const bool New=!Active||Back!=Returning||FMath::Abs(Along-Feet.Y)>10.;
    if(New)
    {
        Active=true;Returning=Back;Travel=0.;Fade=0.;Speed=0.;Wait=0.;
        Along=Feet.Y+Dir*1.62;
        Location=Point(Along);
    }
    const double Before=Along;
    const double Lead=Back?5.65:2.84+2.81*Ease(21.,13.,Feet.Y);
    const double Distance=FMath::Min(Gap,Lead)-(Along-Feet.Y)*Dir;
    Speed=FMath::FInterpTo(Speed,FMath::Clamp(Distance*2.45,0.,6.55),Dt,7.);
    Along+=Dir*FMath::Min(FMath::Max(Distance,0.),Dt*Speed);
    const FVector Next=Point(Along);
    Travel+=FVector::Dist2D(Next,Location);
    Location=Next;
    Wait=Along==Before||Speed<.1?Wait+Dt:0.;
    const FVector Forward=Valley::Unreal(Point(Along+.22*Dir)-Point(Along-.22*Dir));
    const float Target=Forward.Rotation().Yaw+float(155.*Ease(.42,1.24,Wait));
    Yaw=New?Target:Yaw+FMath::UnwindDegrees(Target-Yaw)*(1.-exp(-8.*Dt));
    Fade=FMath::Min(1.,Fade+Dt*2.9);
    return New;
}
