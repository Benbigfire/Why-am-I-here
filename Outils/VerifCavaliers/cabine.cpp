// Les cabines à toit : dans leur wagon, la sortie libre, et rentrées quand le panneau passe.
//   g++ -std=c++17 -I../../Source/Arcanes cabine.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/cabine && /tmp/cabine
#include "ArcMapCore.h"
#include "ArcRideCore.h"
#include "ArcTrainCore.h"
#include <cstdio>
using namespace ArcTrain;
int main(){ ArcMap::FMap M; ArcMap::Generate(M,1,ArcMap::TrainFloor); int bad=0; for(int i=0;i<NumCabins;++i){ float Y=CabinY(i)+CabinDoor; bool f=M.Free(CabinOut,Y,42,RoofZ), in=CarAt(CabinY(i)-210)==CabinCar(i)-1&&CarAt(CabinY(i)+210)==CabinCar(i)-1; bad+=!f||!in; printf("cabine %d Y %.0f sortie libre %d dans son wagon %d ; bouts %.0f %.0f\n",i,CabinY(i),f,in,CabinY(i)-210-Rear(CabinCar(i)),Front(CabinCar(i))-CabinY(i)-210);}
 float was=0,mx=0; for(float w=3;w>-2;w-=1/60.f){float d=Duck(w); if(std::fabs(w)<.12f&&d<.99f)++bad; mx=std::fmax(mx,std::fabs(d-was)); was=d;} printf("rentree : pas max %.2f, defauts %d\n",mx,bad); return bad; }
