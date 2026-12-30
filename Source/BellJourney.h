#pragma once
#include "CoreMinimal.h"

struct FBellJourney
{
    // Rows 0..3 are active spells, rows 4..7 are worn charms.
    int32 Owned=1,Spell=0,Charm=-1,Lamps=0,Tracked=0;
    bool DeepClear=false;
    int Gate=-1;
    float TimeLeft=0, Burst=0, Rest=0, NoticeTime=0;
    // Approach is transient. A save never resumes in the middle of a reveal.
    float Unfurl=0, Invitation=0;
    bool HeardChime=false;
    bool Approach(float Dt,FVector Feet,bool Exploring);
    bool CanSpar(FVector Feet,float Yaw) const;
    FVector2D Wind{0,0};
    FString Notice, Detail;
    static constexpr int Gates=14;
    static constexpr float Limit=39.f;
    static FVector GateAt(int Index);
    static FVector Shrine(int Index);
    static const TCHAR* Item(int Slot);
    static const TCHAR* Hint(int Slot);
    static const TCHAR* Effect(int Slot);
    static const TCHAR* Quest(int Index);
    int Lit() const {return (Lamps&1)+((Lamps>>1)&1)+((Lamps>>2)&1);}
    bool Has(int Slot) const {return Slot>=0&&Slot<8&&(Owned&(1<<Slot));}
    bool Wearing(int Slot) const {return Slot<4?Slot==Spell:Slot-4==Charm;}
    bool Equip(int Slot);
    bool Give(int Slot);
    int NextLamp(FVector Feet) const;
    bool Running() const {return Gate>=0;}
    void BeginRun(){Gate=0;TimeLeft=Limit;Tracked=1;}
    int Race(float Dt,FVector Feet);
    int32 Pack(int Cleared,bool Accepted,bool Won) const;
    bool Load(int32 Data,int& Cleared,bool& Accepted,bool& Won);
};
