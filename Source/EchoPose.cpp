#include "VeilfallWorld.h"
#include "Valley.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Glitchless.h"

void AVeilfallWalker::EchoContact(float Dt)
{
    using Beat=FBellReturn::EBeat;
    if(!bShowEcho||!bCustomHero||!DoubleMesh||!DoubleSkin)
    {
        Echo=FBellReturn();
        return;
    }
    const auto Event=Echo.Step(Trial,Dt);
    if(Event==Beat::Quiet)return;
    const bool Called=Event==Beat::Called;
    if(Called)Cue(SunwellSound::Bell,Echo.Plunge?1.31f:1.58f,.37f);
    else if(Event==Beat::Hit)Cue(SunwellSound::Restore,1.48f,.29f);
    FGlitchless::Track(Called?TEXT("echo_called"):TEXT("echo_return"),
        FGlitchlessAttributes().Add(TEXT("enemy"),Trial.Id()).Add(TEXT("plunge"),Echo.Plunge)
        .Add(TEXT("outcome"),Called?TEXT("called"):Event==Beat::Hit?TEXT("hit"):TEXT("miss")));
    UE_LOG(LogTemp,Display,TEXT("Bell echo %s %s at %.3f, shell %.1f"),Trial.Id(),
        Called?TEXT("call"):Event==Beat::Hit?TEXT("hit"):TEXT("miss"),double(Age),double(Trial.Shell));
}

void AVeilfallWalker::EchoPose(float Dt)
{
    using namespace Valley;
    EchoAlpha=0;
    const bool CanPlay=bShowEcho&&bCustomHero&&CustomHero&&!Scenic()&&!InConversation();
    if(!CanPlay)
    {
        if(DoubleMesh)DoubleMesh->SetVisibility(false);
        History.Clear();Guide={};Echo={};
        return;
    }
    if(!DoubleMesh)
    {
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Spring/M_BellEcho"));
        if(!Material){bShowEcho=false;return;}
        DoubleSkin=UMaterialInstanceDynamic::Create(Material,this);
        DoubleMesh=NewObject<UPoseableMeshComponent>(this);
        DoubleMesh->SetupAttachment(GetRootComponent());
        DoubleMesh->SetVisibility(false);
        DoubleMesh->SetSkinnedAssetAndUpdate(CustomHero->GetSkinnedAsset());
        DoubleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        DoubleMesh->SetGenerateOverlapEvents(false);
        DoubleMesh->SetCastShadow(false);
        DoubleMesh->SetBoundsScale(1.6f);
        for(int I=0;I<DoubleMesh->GetNumMaterials();++I)DoubleMesh->SetMaterial(I,DoubleSkin);
        DoubleMesh->RegisterComponent();
        if(WaterCamera)WaterCamera->HideComponent(DoubleMesh);
    }
    if(Trial.Active())
    {
        Guide={};
        if(Trial.State==FSunTrial::EState::Arrival){History.Clear();EchoClock=0;}
        EchoClock+=Dt;
        if(Trial.Fighting())
            History.Record(EchoClock,CustomHero->GetComponentTransform(),CustomHero->BoneSpaceTransforms,
                           Grip,BladeDir,Echo.Age==0.f);
        // Show the actual contact sample on a late frame, then continue
        // along the same clock. Never rewind or advance the player's rig.
        const double Sample=EchoClock-(Trial.bEchoHit&&Trial.HitAge==0.f?Echo.Age:FBellReturn::Delay);
        if(Echo.Showing()&&History.Read(Sample,Replay))
        {
            const FVector Pivot=Unreal(Trial.Ground(Echo.Pivot));
            const FQuat Turn=FRotator(0,Echo.Turn,0).Quaternion();
            const FVector Source=Replay.Root.GetTranslation();
            const FVector Flank=Unreal(Trial.Ground(Echo.Strike))-Pivot;
            const FVector Reach=Flank.GetSafeNormal2D()*(Flank.Size2D()-Echo.OriginalRadius*100.);
            EchoRoot=Pivot+Turn.RotateVector(Source-Pivot)+Reach;
            if(Trial.bField)
            {
                auto Surface=[](const FVector& P){return 100.*FMath::Max(-.32,Footing(.01*P.Y,-.01*P.X));};
                EchoRoot.Z+=Surface(EchoRoot)-Surface(Source);
            }
            EchoGrip=EchoRoot+Turn.RotateVector(Replay.Grip-Source);
            EchoBlade=Turn.RotateVector(Replay.Blade);
            DoubleMesh->SetWorldLocationAndRotation(EchoRoot,Turn*Replay.Root.GetRotation());
            DoubleMesh->BoneSpaceTransforms=Replay.Pose;
            EchoAlpha=Ease(.0,.13,Echo.Age)*Ease(.98,.73,Echo.Age);
        }
    }
    else
    {
        Echo={};History.Clear();EchoClock=0;
        GuideTime+=Dt;
        // Let the flower have the first introduction. The guide takes over
        // on the bridge whether Kavi sparred or walked straight past it.
        const bool InCorridor=!Patrol.Restored&&Patrol.Cleared()==0&&GuideTime>.47f&&
            (bHeardSena?Feet.Y<30.:Feet.Y<Book.Shrine(0).Y-1.2&&Feet.Y>-1.);
        const bool Appeared=Guide.Step(Dt,Feet,bHeardSena,InCorridor&&NearLantern()!=0&&Book.Tracked!=2);
        if(Guide.Active)
        {
            bool& Seen=bHeardSena?bGuideBack:bGuideSeen;
            if(Appeared&&!Seen)
            {
                Seen=true;
                Cue(SunwellSound::Bell,1.47f,.38f);
                FGlitchless::Track(TEXT("bell_guide"),FString(bHeardSena?TEXT("lake"):TEXT("sena")));
            }
            EchoRoot=Unreal(Guide.Location);
            DoubleMesh->SetWorldLocationAndRotation(EchoRoot,FRotator(0,Guide.Yaw-90.,0).Quaternion());
            auto& Bones=DoubleMesh->BoneSpaceTransforms;
            const auto& Bind=CustomHero->GetSkinnedAsset()->GetRefSkeleton().GetRefBonePose();
            const double Run=Ease(.38,2.72,Guide.Speed);
            const double Phase=fmod(Guide.Travel/RunStride,1.);
            // The first and third Humanoit takes are the idle and the run.
            const double Idle=fmod(Age,double(Takes[0]->GetPlayLength()));
            for(int I=0;I<Bones.Num();++I)
            {
                if(TrackIds[I]==INDEX_NONE||Accessories.Control[I])
                {
                    Bones[I]=Bind[I];
                    continue;
                }
                const FSkeletonPoseBoneIndex J(TrackIds[I]);
                Takes[0]->GetBoneTransform(Bones[I],J,FAnimExtractContext(Idle),false);
                if(Run>0)
                {
                    FTransform Step;
                    Takes[2]->GetBoneTransform(Step,J,FAnimExtractContext(Phase*Takes[2]->GetPlayLength()),false);
                    Bones[I].BlendWith(Step,float(Run));
                }
            }
            EchoAlpha=Guide.Fade*Ease(4.5,2.,FMath::Abs(Feet.X-Path(Feet.Y)))*
                Ease(2.7,4.7,(bHeardSena?33.-Feet.Y:Feet.Y+2.65))*
                Ease(1.25,2.22,FVector::Dist2D(Feet,Guide.Location))*
                (.94-.33*Ease(.3,1.1,Guide.Wait));
        }
    }
    const bool Visible=EchoAlpha>.008f;
    if(DoubleMesh->IsVisible()!=Visible)DoubleMesh->SetVisibility(Visible);
    if(Visible)
    {
        DoubleSkin->SetScalarParameterValue(TEXT("Visibility"),EchoAlpha);
        DoubleSkin->SetScalarParameterValue(TEXT("EchoTime"),Age);
        DoubleSkin->SetScalarParameterValue(TEXT("FeetZ"),EchoRoot.Z);
        DoubleMesh->RefreshBoneTransforms();
    }
}
