// The opponent is a Heron that just landed. Vary the world *after* contact.
bool FSunTrial::Clear(FVector2D,FVector2D,double) const { return Blockers==nullptr; }
FVector FSunTrial::Ground(FVector2D p,bool) const { return {p.X,p.Y,0}; }
void FSunTrial::Wound(float damage,bool,bool echo,bool) {
    Shell-=damage;
    bEchoHit=echo;
    HitAge=0;
}

using Beat = FBellReturn::EBeat;
using State = FSunTrial::EState;
using Move = FSunTrial::EMove;
enum class Scene { Stay, Retreat, Fly, Cover, Defeat, Restart, Simultaneous };

void check(bool ok, const char* reason) {
    if(!ok) { std::cerr << "FAIL: " << reason << '\n'; std::exit(1); }
}

void replay(int hz, Scene scene) {
    const float dt=1.f/hz;
    FSunTrial r;
    r.State=State::Duel;
    r.Stage=3;
    r.Move=Move::Rest;
    r.LastCast=Move::Plunge;
    r.Player={0,-1.8};
    r.Enemy={0,0};
    r.bDownstrikeHit=true;
    r.HitAge=0;
    r.Shell=256;
    FBellReturn echo;
    check(echo.Step(r,dt)==Beat::Called,"initial cut should call an echo");
    check(std::abs(echo.Strike.X-2.35)<1e-5 && std::abs(echo.Strike.Y)<1e-5,"flank");

    TArray<FVector> wall;
    if(scene==Scene::Retreat) r.Enemy={6,0};
    if(scene==Scene::Fly) r.Move=Move::Flight;
    if(scene==Scene::Cover) { r.bField=true; r.Blockers=&wall; }
    if(scene==Scene::Defeat) r.State=State::Defeat;
    if(scene==Scene::Restart) { r.State=State::Arrival; echo.Step(r,dt); r.State=State::Duel; }
    int hits=0,misses=0;
    bool deferred=false;
    for(int i=0;i<2*hz;++i) {
        r.HitAge+=dt;
        bool clash=scene==Scene::Simultaneous && !deferred && echo.Age+dt>=echo.Delay;
        if(clash) { r.HitAge=0; deferred=true; }
        const Beat beat=echo.Step(r,dt);
        if(clash) check(beat==Beat::Quiet && echo.Pending,"player contact gets the frame");
        check(beat!=Beat::Called,"an echo cannot summon itself");
        if(beat==Beat::Hit || beat==Beat::Miss) {
            check(echo.Age>=echo.Delay && echo.Age<echo.Delay+(deferred?2:1)*dt+.001,"return window");
            if(beat==Beat::Hit) ++hits;
            else ++misses;
        }
    }
    const bool hit=scene==Scene::Stay || scene==Scene::Simultaneous;
    const bool cancel=scene==Scene::Defeat || scene==Scene::Restart;
    check(hits==int(hit) && misses==int(!hit&&!cancel),"expected hit, miss or cancellation");
    check(r.Shell==(hit?224.f:256.f) && r.bEchoHit==hit,"damage applies exactly once");
}

int main() {
    static_assert(FBellReturn::Delay==.64f,"update the public timing notes if the delay changes");
    for(int hz:{15,30,60,75,120,240}) {
        for(auto scene:{Scene::Stay,Scene::Retreat,Scene::Fly,Scene::Cover,Scene::Defeat,
                        Scene::Restart,Scene::Simultaneous}) replay(hz,scene);
        std::cout << hz << " Hz: 7 cases passed\n";
    }
}
