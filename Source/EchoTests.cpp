#include "BellEcho.h"
#include "Valley.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVeilEchoTest,"Veilfall.Combat.BellEcho",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FVeilEchoTest::RunTest(const FString& Parameters)
{
    using Beat=FBellReturn::EBeat;
    for(int Hz:{15,30,60,75,120,240})
    {
        const float Dt=1.f/Hz;
        for(int Variant=0;Variant<6;++Variant)
        {
            FBellReturn E;
            FSunTrial R;
            R.Stage=3;R.State=FSunTrial::EState::Duel;
            R.Player={0.,-1.8};R.Enemy={0.,0.};
            R.Shell=R.MaxShell=320;
            R.Move=FSunTrial::EMove::Rest;
            R.LastCast=FSunTrial::EMove::Plunge;
            R.bDownstrike=true;
            R.StrikeContact(true);
            TestTrue(TEXT("A landing records the return"),E.Step(R,Dt)==Beat::Called&&E.Pending&&R.Shell==256.f);
            TestTrue(TEXT("Strike is on the flank"),FMath::IsNearlyEqual(E.Strike.X,2.35)&&FMath::IsNearlyZero(E.Strike.Y));
            TArray<FVector> Posts;
            if(Variant==1)R.Enemy={6.,0.};
            if(Variant==2)R.Move=FSunTrial::EMove::Flight;
            if(Variant==3)R.State=FSunTrial::EState::Defeat;
            if(Variant==4){R.bField=true;Posts.Add({-.92,60.3,.4});R.Blockers=&Posts;}
            if(Variant==5){R.State=FSunTrial::EState::Arrival;E.Step(R,Dt);R.State=FSunTrial::EState::Duel;}
            int Hits=0;
            for(int I=0;I<Hz*2;++I)
            {
                R.HitAge+=Dt;
                const Beat Event=E.Step(R,Dt);
                if(Event==Beat::Hit)
                {
                    ++Hits;
                    TestTrue(TEXT("Replayed once on the right frame"),E.Age>=E.Delay&&E.Age<E.Delay+Dt+.001f&&R.bEchoHit);
                }
            }
            TestTrue(TEXT("Reach, flight, defeat, cover and restart cancel the return"),
                     Variant==0?Hits==1&&R.Shell==224.f:Hits==0&&R.Shell==256.f);
            TestTrue(TEXT("The return never counts as a second player strike"),R.BladeHits==1);
        }
        FBellHistory H;
        TArray<FTransform> Pose{FTransform::Identity};
        FBellFrame Sample;
        for(int I=0;I<=Hz*3;++I)
        {
            const double Time=double(I)/Hz;
            Pose[0].SetLocation(FVector(10.*Time,1.,0.));
            H.Record(Time,FTransform::Identity,Pose,FVector(0.,Time,0.),FVector::ForwardVector,I==Hz*2);
        }
        TestTrue(TEXT("Bounded history supports exact interpolated pose"),
            H.Read(2.36,Sample)&&FMath::IsNearlyEqual(Sample.Pose[0].GetLocation().X,23.6,.001)&&
            FMath::IsNearlyEqual(Sample.Grip.Y,2.36,.001)&&H.Count<=H.Capacity);
        H.Clear();
        TestFalse(TEXT("No stale sword after leaving the fight"),H.Read(2.5,Sample));
        FBellGuide G;
        for(bool Back:{false,true})
        {
            const FVector Feet(Valley::Path(12),12.,0.);
            for(int I=0;I<Hz*4;++I)G.Step(Dt,Feet,Back,true);
            TestTrue(TEXT("Waits ahead of Kavi, facing back"),(G.Along-Feet.Y)*(Back?1.:-1.)>5.2&&
                FMath::Abs(G.Along-Feet.Y)<5.7&&G.Speed<.1&&G.Wait>.5);
            G.Step(Dt,Feet,Back,false);
            TestFalse(TEXT("Cleared on dialogue"),G.Active);
        }
    }
    return true;
}
#endif
