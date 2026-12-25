// Écrit, pour chaque image, la pose du coffre calculée par le jeu (ArcCoffreCore.h).   ./poses images_par_seconde ouverture durée
#include "ArcCoffreCore.h"
#include <cstdio>
#include <cstdlib>
int main(int, char** V)
{
	const float Fps = std::atof(V[1]), Open = std::atof(V[2]), Len = std::atof(V[3]);
	for (int i = 0; i < int(Len * Fps + 0.5f); ++i)
	{
		const float T = i / Fps;
		const ArcCoffre::FPose P = T < Open ? ArcCoffre::Closed(T) : ArcCoffre::Opening(T - Open);
		std::printf("%f %f %f %f %f %f %f\n", T, P.Lid, P.Hop, P.Wide, P.High, P.Roll, P.Glow);
	}
}
