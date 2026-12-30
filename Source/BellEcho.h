#pragma once
#include "Trial.h"

// The bell remembers one contact. Its return is a second physical blow at
// the original spot, never homing damage on the target that caused it.
struct FBellReturn
{
    enum class EBeat : uint8 { Quiet, Called, Hit, Miss };
    static constexpr float Delay=.64f;
    static constexpr float Tail=.34f;
    float Age=2.f;
    float Power=0;
    bool First=true, Pending=false, Plunge=false, Landed=false;
    FVector2D Strike{0.,0.}, Pivot{0.,0.};
    double Turn=0.,OriginalRadius=0.;
    bool Showing() const {return Age<Delay+Tail;}
    EBeat Step(FSunTrial& R,float Dt);
};

// Sample the pose *after* foot planting and secondary motion, with grip in
// the same space. Bound recording cost even on high refresh rate displays.
struct FBellFrame
{
    double Time=0.;
    FTransform Root;
    TArray<FTransform> Pose;
    FVector Grip{},Blade{};
};
struct FBellHistory
{
    static constexpr int Capacity=48;
    TArray<FBellFrame> Frames;
    int Head=0,Count=0;
    void Clear(){Count=Head=0;}
    void Record(double T,const FTransform& Root,const TArray<FTransform>& Pose,
                FVector Grip,FVector Blade,bool Contact);
    const FBellFrame& Ago(int I) const {return Frames[(Head+Capacity-1-I)%Capacity];}
    bool Read(double T,FBellFrame& Out) const;
};

// The guide stays a few steps ahead. The same curve is used for both
// directions, with distance-based animation so pausing plants both feet.
struct FBellGuide
{
    double Along=24.,Travel=0.,Speed=0.,Fade=0.,Wait=0.;
    bool Active=false,Returning=false;
    FVector Location=FVector::ZeroVector;
    float Yaw=0;
    FVector Point(double Y) const;
    bool Step(double Dt,FVector Feet,bool Back,bool Allowed);
};
