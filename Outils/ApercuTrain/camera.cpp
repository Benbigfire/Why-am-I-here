// La caméra du jeu à bord du train, pour voyage.py :  g++ -I../../Source/Arcanes camera.cpp -o /tmp/cam
// /tmp/cam quai porte(0 à 3) x y [x y ...]  ->  LOIN et GARE de la vue du quai
// /tmp/cam heros_x heros_y heros_z inclinaison  ->  place de l'œil (cm)
#include <algorithm>
#include <cmath>
#include "ArcCouchFrame.h"
#include "ArcTrainCore.h"
#include <cstdio>
#include <cstdlib>
int quai(int c,char**v){ using namespace ArcCouchFrame; const float D=ArcTrain::Doors[atoi(v[2])]; FPoint H[4]; int n=0; for(int i=3;i+1<c;i+=2)H[n++]={float(atof(v[i])),D+float(atof(v[i+1])),0}; FAngle A; const FFrame F=ArcTrain::QuayFrame(H,n,D,16/9.f,A); const float a=Rad(A.Pitch); printf("%f %f %f 0 %f\n%f\n",F.Center.X-std::cos(a)*F.Dist,F.Center.Y,F.Center.Z+std::sin(a)*F.Dist,A.Pitch,D); return 0; }
int main(int c,char**v){ if(v[1][0]=='q')return quai(c,v); using namespace ArcCouchFrame; float HX=atof(v[1]),HY=atof(v[2]),HZ=atof(v[3]),P=atof(v[4]),Half=c>5?atof(v[5]):1150; FAngle A; A.Pitch=P; float As=16/9.f;
 float Mid=std::min(std::max(HY,-ArcTrain::HalfLong+Half-250.f),ArcTrain::HalfLong-Half+350.f); FPoint Q[4]; int n=0; for(int s=-1;s<=1;s+=2){Q[n++]={-ArcTrain::HalfWide-60.f,Mid+s*Half,ArcTrain::RailZ};Q[n++]={ArcTrain::HalfWide,Mid+s*Half,ArcTrain::RoofZ+260};}
 FFrame F=Fit(Q,4,As,A); FPoint H{HX,HY,HZ}; F=Near(F,&H,1,As,A,ArcTrain::ViewTight,ArcTrain::ViewShare); F=Lower(F,Q,4,As,c>6?atof(v[6]):.86f,A); F=UnderBanner(F,&H,1,As,A);
 float a=Rad(P); printf("%f %f %f\n",F.Center.X-std::cos(a)*F.Dist,F.Center.Y,F.Center.Z+std::sin(a)*F.Dist); }
