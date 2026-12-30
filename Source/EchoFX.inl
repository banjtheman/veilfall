// Gossamer filaments in the existing Veil batch, no new particle system.
namespace Sunwell
{
void BellThreads(FPaint& M,V Base,V Hand,V Blade,double A,double T,
                 const FBellGuide& Guide,const FBellReturn& Echo,FVector Walker)
{
    using namespace FX;
    using Valley::Ease;
    if(A<.008)return;
    const bool Path=Guide.Active;
    const double Hit=Ease(.31,.01,abs(double(Echo.Age)-FBellReturn::Delay));
    const double Ring=Path?fmod(T*.63,1.):FMath::Min(1.,double(Echo.Age)*1.32);
    for(int J:{-1,1})
    {
        // Twin broken ripples below the silhouette, always level with the surface.
        Stroke(M,Thread,22,[&](double S)
        {
            const double U=J*1.571+2.82*S+Ring*1.23;
            const V D=X*cos(U)+Y*sin(U);
            const double FadeIn=A*sin(S*UE_DOUBLE_PI)*sin(Ring*UE_DOUBLE_PI);
            return FStroke{Base+D*(21.+Ring*75)+Z*6.,D*4.8,
                           Fade(J==1?Sunlight:Pearl,FadeIn),S};
        });
        // Fine strands curl off the shoulder like the bell's silk ties.
        const V Behind=Path?-FRotator(0.,Guide.Yaw,0.).Vector():X*J;
        const V Side=V::CrossProduct(Z,Behind)*J;
        Stroke(M,Thread,17,[&](double S)
        {
            const double W=T*3.5-S*5.+J;
            const V P=Base+Behind*(13+115*S)+Side*(21.+S*(49.+19.*sin(W)))+
                      Z*(129.-S*(103.+18.*cos(W)));
            return FStroke{P,Z*(10.-S*7.),Fade(J==1?Sunlight:Mist,.84*A*sin(S*UE_DOUBLE_PI)),S*1.7};
        });
    }
    for(int I=0;I<20;I++)
    {
        const double S=fmod(T*(.51+.045*(I%6))+.618*I,1.);
        const double U=I*2.4+S*2.5;
        const V P=Base+(X*sin(U)+Y*cos(U))*(22.+S*47)+Z*(201.*S);
        Halo(M,P,(Y*cos(U)+X*sin(U))*3.,Z*(I%4?4.:8.),Fade(I%4?Sunlight:Mist,A*sin(S*UE_DOUBLE_PI)));
    }
    if(Path)
    {
        // The two rails follow the real heightfield across the causeway.
        const double Start=Walker.Y+(Guide.Returning?.52:-.52);
        for(int J:{-1,1})
        {
            Stroke(M,Thread,24,[&](double S)
            {
                const double Y0=FMath::Lerp(Start,Guide.Along,S);
                const double U=T*3.1-S*7.;
                const double X0=Valley::Path(Y0)+J*(.33+.14*sin(U));
                const V P=Valley::Unreal({X0,Y0,Valley::Footing(X0,Y0)})+Z*(7.+4.*sin(U));
                return FStroke{P,Y*(6.+3.*sin(U)),Fade(Sunlight,A*(.56+.24*cos(U))*sin(S*UE_DOUBLE_PI)),2*S};
            });
        }
        return;
    }
    const V Tip=Hand+Blade*SunBlade::Reach;
    const V Edge=V::CrossProduct(Blade,V::UpVector).GetSafeNormal();
    const V Flat=Edge.IsNearlyZero()?Y:Edge;
    Stroke(M,Thread,9,[&](double U)
    {
        return FStroke{FMath::Lerp(Hand,Tip,U),(Z+Flat)*((8+Hit*9.)*(1.-.65*U)),Fade(Sunlight,A),U};
    });
    M.Rod(Hand,Tip,1.55,Fade(Pearl,A),4);
    Halo(M,Tip,Flat*13.,Z*17.,Fade(White,A));
    Halo(M,Hand,Flat*29.,Z*34.,Fade(Mist,A*.57));
    if(Echo.Landed&&Hit>0.)
        Halo(M,Tip,(X+Y)*37.,Z*50.,Fade(Sunlight,A*Hit));
}
}
