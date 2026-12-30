// Des bandits à revolver autour d'un héros immobile, dans chaque wagon : combien restent sur place 10 s ? (V=1 : détail)
//   g++ -O2 -std=c++17 -I../../Source/Arcanes immobiles.cpp ../../Source/Arcanes/ArcPackCore.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/immobiles && /tmp/immobiles
#include "ArcPackCore.h"
#include "ArcTrainCore.h"
#include <cstdio>
#include <random>
#include <algorithm>
using namespace ArcMap; using namespace ArcPack;
int main(int c,char**v){ FMap M; Generate(M,7,TrainFloor); FNav Nav; Nav.Build(M); std::mt19937 G(3); auto U=[&](float a,float b){return a+(b-a)*(G()/4294967296.f);};
 for(int car=0;car<14;++car){ int still=0,blind=0,n=0; int shown=-(getenv("V")!=0);
 for(int t=0;t<150;++t){ auto&C=ArcTrain::Train[car]; FPt H=M.Safe({U(-450,450),U(C.Rear+30,C.Front()-30),U(0,1)<.5f?0.f:500.f},40);
  const int nb=1+t%4; std::vector<FBody> B(nb); std::vector<FBody*> P; std::vector<FPt> At(nb); std::vector<float> St(nb,0),Cd(nb,1),W(nb,0),Vis(nb,0); std::vector<char> done(nb,0);
  for(int i=0;i<nb;++i){B[i].R=38;B[i].Keep=840;B[i].bRanged=true;B[i].T=RollTemper(G());B[i].Pos=M.Safe({U(-450,450),H.Y+U(-1200,1200),U(0,1)<.5f?0.f:500.f},43);At[i]=B[i].Pos;P.push_back(&B[i]);}
  float pc=0; const float dt=1/30.f;
  for(float T=0;T<30;T+=dt){ pc-=dt; if(pc<=0){pc=.1f;Plan(P,{{0,H}},M,T,.1f);}
   for(int i=0;i<nb;++i){auto&b=B[i]; Cd[i]-=dt; bool see=Clear(M,b.Pos,H); if(W[i]>0){W[i]-=dt;b.bBusy=true;if(W[i]<=0){Cd[i]=2.4f*b.T.Cooldown;b.bBusy=false;}}
    else { FPt D=Move(b,M,Nav,dt); for(float o:{0.f,.6f,-.6f,1.2f,-1.2f}){float L=std::hypot(D.X,D.Y);if(L<.01f)break;float a=std::atan2(D.Y,D.X)+o,s=400*dt*L*std::cos(o);FPt Q{b.Pos.X+std::cos(a)*s,b.Pos.Y+std::sin(a)*s};Q.Z=M.FloorAt(Q.X,Q.Y,b.Pos.Z); if(std::fabs(Q.Z-b.Pos.Z)>45||!M.Free(Q.X,Q.Y,36,Q.Z))continue; b.Pos=Q;break;}
     if(Cd[i]<=0){ if(!see)Cd[i]=.2f; else if(std::hypot(b.Pos.X-H.X,b.Pos.Y-H.Y)<1240)W[i]=.6f; } }
    if(std::hypot(b.Pos.X-At[i].X,b.Pos.Y-At[i].Y)>50){At[i]=b.Pos;St[i]=0;Vis[i]=0;} St[i]+=dt; if(see)Vis[i]+=dt;
    if(St[i]>10&&!done[i]){ if(shown<0&&getenv("V"))printf("  im car%d B(%.0f %.0f %.0f) H(%.0f %.0f) but(%.0f %.0f) d=%.0f\n",car+1,b.Pos.X,b.Pos.Y,b.Pos.Z,H.X,H.Y,b.Goal.X,b.Goal.Y,std::hypot(b.Pos.X-H.X,b.Pos.Y-H.Y));done[i]=1;++still; if(Vis[i]<5){++blind; if(shown++<4)printf("  aveugle car%d B(%.0f %.0f %.0f) H(%.0f %.0f %.0f) but(%.0f %.0f %.0f) aim(%.0f %.0f %.0f)\n",car+1,b.Pos.X,b.Pos.Y,b.Pos.Z,H.X,H.Y,H.Z,b.Goal.X,b.Goal.Y,b.Goal.Z,b.Aim.X,b.Aim.Y,b.Aim.Z);}}
   }} n+=nb; }
 printf("wagon %d : %d bandits, immobiles 10 s %d, dont sans voir %d\n",car+1,n,still,blind);} }
