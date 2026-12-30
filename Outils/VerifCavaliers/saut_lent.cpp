// Le saut à bord quand le jeu rame : écart au trajet prévu, avant et après ArcRide::CatchTime.
// g++ -std=c++17 -I../../Source/Arcanes saut_lent.cpp -o /tmp/saut && /tmp/saut
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include "ArcRideCore.h"
// Saut haut : du cheval (z -100, y -300) au bord (y 0, z 300) puis en place (y 60, z 460). Écart au trajet prévu.
struct V{double y,z;};
V Path(float T){auto L=ArcRide::LeapAt(T,true);return{-300+300*L.Reach+60*L.In,-100+400*L.Reach+160*L.Up+L.Lob};}
int main(){
 auto run=[](bool fix,bool before,auto next){V p=Path(0),v{0,0};float T=0;double worst=0,lo=1e9,hi=-1e9;
  while(true){float Dt=next();T+=Dt; if(T>=ArcRide::High.End())break;
   if(before){p.y+=v.y*Dt;p.z+=v.z*Dt;}
   V n=Path(T+.05f);double s=fix?ArcRide::CatchTime(Dt,.05f):.05;v={(n.y-p.y)/s,(n.z-p.z)/s};double l=std::hypot(v.y,v.z);if(l>4000){v.y*=4000/l;v.z*=4000/l;}
   if(!before){p.y+=v.y*Dt;p.z+=v.z*Dt;}
   V q=Path(T);worst=std::max(worst,std::hypot(p.y-q.y,p.z-q.z));lo=std::min(lo,p.z);hi=std::max(hi,p.z);}
  printf(" %s ecart %5.0f z %5.0f..%5.0f |",fix?"apres":"avant",worst,lo,hi);};
 for(bool before:{false,true}){puts(before?"deplacement avant le calcul":"deplacement apres le calcul");
 for(float d:{1/60.f,1/30.f,.06f,.09f,.12f,.2f,.3f,.4f}){printf("%.3f s:",d);for(bool f:{false,true})run(f,before,[=]{return d;});puts("");}
 printf("irregulier:");for(bool f:{false,true}){std::mt19937 g(4);std::uniform_real_distribution<float>u(.02f,.4f);double w=0;run(f,before,[&]{return u(g);});}
 puts("");}
}
