// Prototypes de styles de mouvement et gestes du saut. Inclus une seule fois, par ArcHeroPose.cpp, dans ArcHeroPose::Detail.
// Un style ne remplace pas les gestes : il change leur ampleur, leur élan, leur inertie et la course.

struct FStyle
{
	float Amp, AmpPos;          // ampleur des gestes (angles, déplacements)
	float Squash;               // écrasement et étirement
	float Hz[NumJoints];        // vitesse de réponse de chaque morceau : plus bas = plus mou
	float Damp[NumJoints];      // 1 = s'arrête net, 0,3 = oscille longtemps
	float HzS, DampS;           // la pâte elle-même
	float Lead;                 // avance de lecture qui compense la mollesse : la frappe reste à l'heure
	float Drag, Smear;          // l'arme traîne derrière la main, puis s'étire dans la vitesse
	float HitStop;              // arrêt sur image à l'impact (s)
	float Lunge;                // fente à l'impact (cm)
	float Twist;                // part de la torsion du corps qui descend jusqu'aux pieds
	float Tilt;                 // bascule à l'accélération et au freinage
	float Look;                 // tête et buste tournés vers ce qui l'intéresse
	float Cycles, Stride, Lift, Bounce, Lean, Waddle, Swing; // multiplicateurs de l'allure
	float Fidget;               // secondes de calme avant une manie
};

const FStyle& Style(EStyle S)
{
	//                              racine corps tete visage brasG brasD arme bouclier jambeG jambeD
	static const FStyle All[NumStyles] = {
		{},
		// Moelleux : une boule de pâte. Tout rebondit, tout arrive un peu en retard, puis dépasse.
		{ 1.12f, 1.15f, 1.55f, { 6.f, 3.9f, 2.7f, 6.f, 3.1f, 3.3f, 2.8f, 2.6f, 7.f, 7.f }, { .75f, .42f, .34f, .7f, .36f, .38f, .32f, .30f, .7f, .7f },
			3.1f, .20f, .055f, .010f, .00005f, 0.f, 6.f, .15f, 1.5f, .7f, .92f, .95f, 1.35f, 2.3f, .9f, 1.5f, 1.2f, 4.f },
		// Nerveux : longue pose tenue, coup instantané, arrêt à l'impact, fente. Le corps reste bas.
		{ 1.30f, 1.22f, .75f, { 9.f, 7.5f, 5.0f, 9.f, 7.f, 8.5f, 6.f, 5.f, 10.f, 10.f }, { .9f, .62f, .55f, .8f, .55f, .60f, .5f, .5f, .85f, .85f },
			6.f, .45f, .022f, .012f, .00022f, .075f, 30.f, .42f, 1.9f, .9f, 1.12f, 1.45f, 1.05f, .45f, 1.9f, .35f, .6f, 6.f },
		// Comédien : élans énormes, il en fait trop, perd l'équilibre et réagit à tout.
		{ 1.42f, 1.30f, 1.25f, { 5.5f, 4.6f, 3.4f, 7.f, 3.9f, 4.1f, 3.4f, 3.2f, 7.f, 7.f }, { .55f, .46f, .40f, .7f, .42f, .42f, .36f, .34f, .7f, .7f },
			4.2f, .30f, .045f, .014f, .00010f, .035f, 14.f, .25f, 2.3f, 1.25f, 1.12f, .85f, 1.9f, 1.3f, .5f, 2.1f, 2.0f, 2.2f },
	};
	return All[S];
}

/** Gestes du saut (0,55 s) et des réactions au monde. L'attaque en saut est jouée avec, pour élan, le temps qui reste avant l'impact. */
void AddJumps(FBank& B, EHero Hero)
{
	switch (Hero)
	{
	case Guerrier:
		// Trop lourd pour ça : il pédale dans le vide, épée au ciel.
		B["saut"] = { FMaker().Legs().Face(Attaque).At(0.07f, Freine).Sq(Corps, 0.2f).Rot(Corps, -10, 0, 0).Pos(BrasD, 6, 6, 62).Rot(BrasD, -20, 0, 14).Pos(BrasG, 10, -8, 34).Pos(JambeG, 24, 0, 16).Rot(JambeG, -20, 0, 0).Pos(JambeD, -22, 0, 10).Rot(JambeD, 30, 0, 0)
			.At(0.20f).Pos(JambeG, -20, 0, 14).Rot(JambeG, 30, 0, 0).Pos(JambeD, 24, 0, 20).Rot(JambeD, -20, 0, 0).Rot(Corps, 4, 0, 0)
			.At(0.33f).Face(Peur).Pos(JambeG, 24, 0, 18).Rot(JambeG, -20, 0, 0).Pos(JambeD, -18, 0, 14).Rot(JambeD, 26, 0, 0).Pos(BrasG, 0, -26, 48)
			.At(0.48f).Pos(JambeG, 10, -4, -4).Rot(JambeG, 0, 0, 0).Pos(JambeD, 6, 4, -4).Rot(JambeD, 0, 0, 0).Rot(Corps, 12, 0, 0).Sq(Corps, 0.12f)
			.Free().Rest(0.70f, Depasse).C };
		// Il s'abat, épée à deux mains. Elle reste plantée : il tire, tire encore, et ça lâche.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).At(0.10f, Freine).Sq(Corps, 0.26f).Rot(Corps, -34, 0, 0).Pos(BrasD, -14, -26, 98).Rot(BrasD, -78, 0, 0).Pos(BrasG, -4, 26, 84).Rot(Tete, 20, 0, 0).Pos(JambeG, -24, 0, 26).Rot(JambeG, 50, 0, 0).Pos(JambeD, -28, 0, 20).Rot(JambeD, 56, 0, 0)
			.At(0.16f, Accelere).Hit().Sq(Corps, -0.34f).Rot(Corps, 27, 0, 0).Pos(BrasD, 64, -38, 14).Rot(BrasD, 78, -4, 0).Pos(BrasG, 52, 34, 12).Rot(Tete, -30, 0, 0).Pos(JambeG, 20, -8, 0).Rot(JambeG, 0, 0, 0).Pos(JambeD, -26, 8, 0).Rot(JambeD, 20, 0, 0).Shake(3.f)
			.At(0.34f, Freine).Shake(0).Sq(Corps, -0.2f)
			.At(0.44f, Freine).Face(Touche).Free().Rot(Corps, 14, 0, 6).Sq(Corps, 0.14f).Pos(BrasG, 46, 34, 26)
			.At(0.52f, Accelere).Rot(Corps, 34, 0, -4).Sq(Corps, -0.12f)
			.At(0.64f, Accelere).Face(Peur).Rot(Corps, -26, 0, 0).Sq(Corps, 0.16f).Pos(BrasD, 6, -8, 80).Rot(BrasD, -30, 0, 0).Pos(BrasG, 0, -16, 50).Rot(Tete, 10, 0, 0)
			.Rest(0.98f, Depasse).C };
		break;
	case Mage:
		// La robe se gonfle en parachute, une main sur le chapeau.
		B["saut"] = { FMaker().Legs().Face(Peur).At(0.07f, Freine).Sq(Corps, 0.24f).Pos(BrasG, 14, -16, 88).Pos(BrasD, 0, 10, 40).Rot(BrasD, -10, 0, 20).Pos(JambeG, 0, 0, -8).Pos(JambeD, 0, 0, -8)
			.At(0.26f).Rot(Racine, 0, 200, 0).Sq(Corps, -0.16f).Face(Content).Pos(BrasD, 4, 26, 62).Rot(BrasD, 0, 0, 40).Pos(JambeG, 8, 0, 14).Pos(JambeD, -8, 0, 14)
			.At(0.50f).Rot(Racine, 0, 360, 0).Sq(Corps, -0.22f).Rot(Tete, 12, 0, 0).Pos(JambeG, 12, 0, 6).Pos(JambeD, 6, 0, 2)
			.Free().Rest(0.72f, Depasse).C };
		// Suspendu en l'air, tour complet, puis il pointe le bâton vers le bas ; le recul le retourne presque.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).At(0.10f, Freine).Rot(Racine, 0, 250, 0).Sq(Corps, -0.16f).Rot(Corps, -18, 0, 0).Pos(BrasD, -10, 6, 84).Rot(BrasD, -50, 0, 20).Pos(BrasG, 6, -26, 60).Pos(JambeG, -10, 0, 20).Rot(JambeG, 40, 0, 0).Pos(JambeD, -14, 0, 12).Rot(JambeD, 50, 0, 0)
			.At(0.16f, Accelere).Hit().Rot(Racine, 20, 360, 0).Sq(Corps, 0.24f).Rot(Corps, 24, 0, 0).Pos(BrasD, 58, -34, 6).Rot(BrasD, 104, -4, 0).Pos(BrasG, -26, -16, 44).Rot(Tete, -24, 0, 0).Pos(JambeG, -26, 0, 24).Rot(JambeG, 60, 0, 0).Pos(JambeD, -16, 0, 16)
			.At(0.28f, Freine).Face(Peur).Rot(Racine, -30, 360, 0).Pos(Racine, -14, 0, 14).Rot(Corps, -16, 0, 0).Sq(Corps, -0.08f).Pos(BrasD, 10, 20, 66).Rot(BrasD, 20, 0, 40).Pos(BrasG, 10, -20, 66).Pos(JambeG, 22, 0, 20).Rot(JambeG, -30, 0, 0).Pos(JambeD, 18, 0, 26).Rot(JambeD, -30, 0, 0).Rot(Tete, 14, 0, 0)
			.At(0.46f).Rot(Racine, 0, 360, 0).Pos(Racine, 0, 0, 0).Pos(JambeG, 6, 0, 0).Rot(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0).Rot(JambeD, 0, 0, 0)
			.Free().Rest(0.76f, Depasse).C };
		break;
	case Clerc:
		// Il bat des ailes. Il n'a pas d'ailes.
		B["saut"] = { FMaker().Legs().Face(Peur).At(0.05f, Freine).Sq(Corps, 0.18f).Pos(BrasD, 0, 20, 64).Rot(BrasD, 0, 0, 40).Pos(BrasG, 0, -20, 64).Pos(JambeG, 6, -4, 8).Pos(JambeD, 6, 4, 8)
			.At(0.12f).Pos(BrasD, 0, 26, 4).Rot(BrasD, 0, 0, 70).Pos(BrasG, 0, -26, 4)
			.At(0.20f).Pos(BrasD, 0, 20, 64).Rot(BrasD, 0, 0, 40).Pos(BrasG, 0, -20, 64)
			.At(0.28f).Face(Content).Pos(BrasD, 0, 26, 4).Rot(BrasD, 0, 0, 70).Pos(BrasG, 0, -26, 4).Pos(JambeG, 12, -6, 16).Pos(JambeD, 12, 6, 16)
			.At(0.36f).Pos(BrasD, 0, 20, 64).Rot(BrasD, 0, 0, 40).Pos(BrasG, 0, -20, 64)
			.At(0.44f).Face(Peur).Pos(BrasD, 0, 26, 10).Pos(BrasG, 0, -26, 10)
			.At(0.50f).Pos(BrasD, 0, 20, 70).Pos(BrasG, 0, -20, 70).Pos(JambeG, 14, -4, 0).Pos(JambeD, 14, 4, 0)
			.Free().Rest(0.74f, Depasse).C };
		// Une culbute avant, la masse par-dessus, et un énorme « bonk » au sol.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).Pivot(78).At(0.10f, Freine).Pivot(78).Rot(Racine, 250, 0, 0).Sq(Corps, -0.18f).Rot(Corps, 16, 0, 0).Pos(BrasD, -10, -16, 76).Rot(BrasD, -60, 0, 0).Pos(BrasG, 10, 20, 20).Pos(JambeG, 16, 0, 22).Pos(JambeD, 16, 0, 22)
			.At(0.16f, Accelere).Hit().Rot(Racine, 360, 0, 0).Sq(Corps, -0.34f).Rot(Corps, 24, 0, 0).Pos(BrasD, 58, -38, 18).Rot(BrasD, 72, -10, 0).Pos(BrasG, -24, -16, 30).Rot(Tete, -26, 0, 0).Pos(JambeG, 10, -10, 0).Pos(JambeD, 0, 10, 0).Shake(3.f)
			.Unwind().At(0.30f, Freine).Shake(0).Sq(Corps, 0.18f).Pos(Racine, 0, 0, 16).Rot(Corps, 10, 0, 0).Rot(BrasD, 30, -10, 0).Face(Content)
			.At(0.40f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.16f)
			.Free().Rest(0.72f, Depasse).C };
		break;
	case Archer:
		// Salto avant, bras le long du corps.
		B["saut"] = { FMaker().Legs().Face(Content).Pivot(78).At(0.06f, Freine).Pivot(78).Rot(Racine, 14, 0, 0).Sq(Corps, 0.2f).Pos(BrasG, -18, 0, 20).Rot(BrasG, 40, 0, 0).Pos(BrasD, -26, 6, 20).Pos(JambeD, -20, 0, 6).Rot(JambeD, 40, 0, 0)
			.At(0.24f).Rot(Racine, 190, 0, 0).Sq(Corps, -0.2f).Pos(JambeG, 14, 0, 26).Pos(JambeD, 14, 0, 26).Rot(JambeD, 0, 0, 0)
			.At(0.44f, Freine).Rot(Racine, 360, 0, 0).Sq(Corps, 0.1f).Pos(JambeG, 16, 0, 2).Pos(JambeD, -8, 0, 0).Pos(BrasG, 4, -16, 40).Rot(BrasG, 10, 0, 0).Pos(BrasD, 0, 22, 46)
			.Unwind().Free().Rest(0.66f, Depasse).C };
		// Tête en bas, il tire entre ses pieds, puis finit son salto.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).Pivot(78).At(0.10f, Freine).Pivot(78).Rot(Racine, -150, 0, 0).Sq(Corps, 0.12f).Rot(Corps, 0, 48, 0).Rot(Tete, 0, -46, 0).Pos(BrasG, 34, -8, 34).Rot(BrasG, 60, -48, 0).Pos(BrasD, 0, -80, 38).Pos(JambeG, 18, 0, 10).Rot(JambeG, -30, 0, 0).Pos(JambeD, -12, 0, 16).Rot(JambeD, 40, 0, 0)
			.At(0.14f, Accelere).Hit().Rot(Racine, -186, 0, 0).Sq(Corps, -0.14f).Pos(BrasD, -20, -20, 50).Rot(BrasG, 70, -48, 0)
			.At(0.36f, Freine).Face(Content).Rot(Racine, -350, 0, 0).Rot(Corps, 0, 10, 0).Rot(Tete, 0, 0, 0).Pos(BrasG, 6, -18, 40).Rot(BrasG, 10, 0, 0).Pos(BrasD, 0, 24, 48).Pos(JambeG, 10, 0, 4).Rot(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 4).Rot(JambeD, 0, 0, 0)
			.At(0.42f).Rot(Racine, -360, 0, 0).Unwind().Free().Rest(0.70f, Depasse).C };
		break;
	case Necromancien:
		// C'est le livre qui saute. Lui, il s'accroche.
		B["saut"] = { FMaker().Legs().Face(Peur).At(0.08f, Freine).Sq(Corps, 0.28f).Rot(Corps, -8, 0, 0).Tome(4, -6, 66, -14, 0, 0).Book(0.3f).Pos(BrasD, 24, -30, 72).Pos(JambeG, -10, 0, -6).Rot(JambeG, 24, 0, 0).Pos(JambeD, -18, 0, -4).Rot(JambeD, 34, 0, 0)
			.At(0.18f).Book(-0.2f).Tome(4, -6, 72, -8, 0, 8)
			.At(0.28f).Book(0.4f).Tome(4, -6, 64, -14, 0, -8).Pos(JambeG, 12, 0, 4).Rot(JambeG, -20, 0, 0).Pos(JambeD, 4, 0, 8).Rot(JambeD, -10, 0, 0)
			.At(0.38f).Book(-0.2f).Tome(4, -6, 72, -8, 0, 6)
			.At(0.50f).Book(0.2f).Sq(Corps, 0.1f)
			.Free().Rest(0.78f, Depasse).C };
		// Il plane, bras ouvert, et le livre crache vers le sol.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).At(0.10f, Freine).Rot(Racine, 22, 0, 0).Sq(Corps, 0.1f).Rot(Corps, -20, -18, 0).Tome(-6, -10, 40, -30, 0, 0).Book(0.9f).Pos(BrasD, -20, 24, 70).Rot(BrasD, -30, 0, 40).Pos(JambeG, -24, 0, 18).Rot(JambeG, 56, 0, 0).Pos(JambeD, -30, 0, 10).Rot(JambeD, 64, 0, 0)
			.At(0.16f, Accelere).Hit().Rot(Racine, 30, 0, 0).Rot(Corps, 24, 12, 0).Sq(Corps, -0.12f).Tome(40, -4, 14, 84, 0, 0).Book(-0.14f).Pos(BrasD, 40, 10, 30).Rot(BrasD, 40, 0, 0).Rot(Tete, -30, 0, 0).Shake(2.5f)
			.At(0.34f, Freine).Shake(0).Rot(Racine, 6, 0, 0).Tome(26, -4, 24, 50, 0, 10).Book(0.1f).Pos(JambeG, 0, 0, 6).Rot(JambeG, 0, 0, 0).Pos(JambeD, -6, 0, 4).Rot(JambeD, 10, 0, 0)
			.Free().Rest(0.72f, Depasse).C };
		break;
	case Pistolero:
		// Une main sur le chapeau, l'autre qui vise encore ; les pans du manteau font le reste.
		B["saut"] = { FMaker().Legs().Face(Content).At(0.07f, Freine).Sq(Corps, 0.2f).Rot(Corps, -8, -14, 0).Pos(BrasG, 14, 24, 90).Pos(BrasD, 24, 4, 40).Pos(JambeG, 26, -4, 22).Rot(JambeG, -40, 0, 0).Pos(JambeD, -22, 4, 14).Rot(JambeD, 50, 0, 0)
			.At(0.34f).Rot(Corps, 6, -10, 0).Rot(Bouclier, -10, 0, 0).Pos(JambeG, 20, -6, 16).Pos(JambeD, -16, 6, 20)
			.At(0.50f).Rot(Corps, 12, 0, 0).Sq(Corps, 0.1f).Rot(Bouclier, 0, 0, 0).Pos(JambeG, 10, -6, 0).Rot(JambeG, 0, 0, 0).Pos(JambeD, -4, 6, 0).Rot(JambeD, 0, 0, 0)
			.Free().Rest(0.72f, Depasse).C };
		// Il plonge sur le côté, comme au cinéma, et tire à l'horizontale.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).At(0.10f, Freine).Rot(Racine, 10, 0, 56).Pos(Racine, 0, -16, 16).Sq(Corps, 0.14f).Rot(Corps, 0, -16, 0).Rot(Tete, 0, 12, -30).Pos(BrasD, 26, -10, 30).Pos(BrasG, 30, 12, 30).Pos(JambeG, -22, 0, 14).Rot(JambeG, 40, 0, 0).Pos(JambeD, -10, 0, 22).Rot(JambeD, 20, 0, 0)
			.At(0.16f, Accelere).Hit().Rot(Racine, -6, 0, 64).Rot(Corps, -14, -10, 0).Pos(BrasD, 8, -10, 46).Rot(BrasD, -34, 0, 0).Pos(BrasG, 12, 12, 44).Pos(Bouclier, 0, 0, 12).Shake(2.4f)
			.At(0.34f, Freine).Shake(0).Rot(Racine, 10, 0, 20).Pos(Racine, 0, -6, 4).Rot(BrasD, 0, 0, 0).Pos(Bouclier, 0, 0, 0).Pos(JambeG, 0, 0, 4).Rot(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 4).Rot(JambeD, 0, 0, 0)
			.At(0.44f).Rot(Racine, 0, 0, 0).Pos(Racine, 0, 0, 0).Sq(Corps, -0.2f)
			.Free().Rest(0.72f, Depasse).C };
		break;
	default:
		// Saut de vedette, jambes écartées, main sur le chapeau.
		B["saut"] = { FMaker().Legs().Face(Content).At(0.08f, Freine).Sq(Corps, 0.22f).Rot(Corps, -14, 0, 8).Pos(BrasG, 6, 0, 10).Rot(Arme, 0, 0, 16).Pos(BrasD, 0, 20, 60).Pos(JambeG, 10, -22, 14).Rot(JambeG, 0, 0, -40).Pos(JambeD, 10, 22, 14).Rot(JambeD, 0, 0, 40)
			.At(0.34f).Rot(Corps, -8, 0, -8).Pos(Bouclier, 0, 0, 12).Pos(JambeG, 14, -26, 20).Pos(JambeD, 14, 26, 20)
			.At(0.50f).Rot(Corps, 6, 0, 0).Pos(Bouclier, 0, 0, 18).Pos(JambeG, 8, 0, 0).Rot(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0).Rot(JambeD, 0, 0, 0)
			.Free().Rest(0.72f, Depasse).C };
		// Moulinet du bras, accord en plein ciel, et il retombe à genoux comme une vedette.
		B["saut_attaque"] = { FMaker().Legs().Face(Attaque).At(0.10f, Freine).Sq(Corps, 0.24f).Rot(Corps, -30, 0, 0).Rot(Tete, -14, 0, 0).Pos(BrasD, -10, 24, 84).Rot(Arme, 24, 0, 24).Pos(BrasG, 6, -10, 16).Pos(JambeG, 22, -10, 24).Rot(JambeG, -40, 0, 0).Pos(JambeD, -26, 10, 16).Rot(JambeD, 60, 0, 0).Pos(Bouclier, 0, 0, 10)
			.At(0.16f, Accelere).Hit().Sq(Corps, -0.22f).Rot(Corps, 22, 0, 0).Rot(Tete, 10, 0, -10).Pos(BrasD, 10, 0, -26).Rot(Arme, -14, 0, 0).Pos(BrasG, 0, 6, -4).Shake(2.6f)
			.At(0.36f, Freine).Shake(0).Face(Content).Rot(Corps, -24, 0, 10).Sq(Corps, -0.16f).Rot(Tete, -8, 0, 12).Pos(JambeG, 22, -8, 0).Rot(JambeG, 0, 0, 0).Pos(JambeD, -20, 8, 2).Rot(JambeD, 50, 0, 0).Pos(BrasD, 6, 24, 66)
			.At(0.52f).Pos(BrasD, 6, 24, 70)
			.Free().Rest(0.80f, Depasse).C };
		break;
	}

	// Le mur ne bouge pas. Lui, si : aplati, puis il se redresse en secouant la tête.
	B["mur"] = { FMaker().Legs().Face(Touche).At(0.05f, Accelere).Hit().Pos(Racine, 10, 0, 0).Rot(Corps, -6, 0, 0).Sq(Corps, 0.24f).Pos(BrasD, 22, 26, 34).Pos(BrasG, 22, -26, 34).Rot(Tete, -14, 0, 0)
		.At(0.16f, Freine).Pos(Racine, -22, 0, 10).Rot(Racine, -16, 0, 0).Sq(Corps, -0.2f).Rot(Tete, 24, 0, 0).Pos(JambeG, 14, 0, 10)
		.At(0.30f, Accelere).Pos(Racine, -30, 0, 0).Rot(Racine, 0, 0, 0).Pos(JambeG, 0, 0, 0).Pos(BrasD, 0, 6, 0).Pos(BrasG, 0, -6, 0)
		.At(0.42f).Free().Rot(Tete, 6, 34, 10).At(0.52f).Rot(Tete, 6, -34, -10).At(0.62f).Rot(Tete, 6, 24, 6)
		.Rest(0.90f, Depasse).C };
	// Sorti de l'eau : il s'ébroue comme un chien.
	{
		FMaker M;
		M.At(0.10f, Freine).Face(Touche).Sq(Corps, -0.22f).Rot(Corps, 18, 0, 0);
		for (int i = 0; i < 6; ++i)
		{
			const float D = i % 2 ? -1.f : 1.f;
			M.At(0.17f + 0.065f * float(i)).Sq(Corps, 0.06f).Rot(Corps, 10, 26 * D, 8 * D).Rot(Tete, 0, 30 * D, -14 * D).Pos(BrasD, 0, 12 + 10 * D, 18).Rot(BrasD, 0, 0, 20 + 10 * D).Pos(BrasG, 0, -12 + 10 * D, 18);
		}
		M.At(0.64f).Face(Content).Rot(Corps, -8, 0, 0).Rot(Tete, 0, 0, 0).Sq(Corps, 0.1f);
		B["ebroue"] = { M.Rest(0.90f, Depasse).C };
	}
	// Coffre : trop lourd, trop lourd... le couvercle cède et il part en arrière.
	B["coffre"] = { FMaker().Legs().Face(Attaque).At(0.14f, Freine).Sq(Corps, -0.24f).Rot(Corps, 30, 0, 0).Pos(BrasD, 40, -10, 4).Pos(BrasG, 40, 10, 4).Rot(Tete, -18, 0, 0).Shake(1.f)
		.At(0.50f).Sq(Corps, -0.12f).Rot(Corps, 22, 0, 6).Shake(2.6f).Face(Touche)
		.At(0.60f, Accelere).Hit().Shake(0).Face(Peur).Sq(Corps, 0.24f).Rot(Corps, -26, 0, 0).Pos(Racine, -16, 0, 22).Pos(BrasD, 10, 16, 84).Pos(BrasG, 10, -16, 84).Pos(JambeG, 14, 0, 12).Pos(JambeD, 18, 0, 8)
		.At(0.76f, Accelere).Pos(Racine, -24, 0, 0).Sq(Corps, -0.24f).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0).Face(Content)
		.At(0.92f, Freine).Free().Pos(Racine, -24, 0, 34).Sq(Corps, 0.18f).Rot(Corps, 0, 0, 12)
		.At(1.06f, Accelere).Pos(Racine, -24, 0, 0).Sq(Corps, -0.18f).Rot(Corps, 0, 0, -8)
		.At(1.20f, Freine).Pos(Racine, -20, 0, 22).Sq(Corps, 0.12f)
		.At(1.32f, Accelere).Pos(Racine, -16, 0, 0).Sq(Corps, -0.14f)
		.Rest(1.6f, Depasse).C };
	// Il aperçoit quelque chose : petit sursaut, puis il se penche pour mieux voir.
	B["surprise"] = { FMaker().At(0.05f, Freine).Face(Peur).Sq(Corps, -0.18f)
		.At(0.14f, Freine).Pos(Racine, -6, 0, 30).Sq(Corps, 0.22f).Rot(Corps, -14, 0, 0).Pos(BrasD, 0, 12, 34).Pos(BrasG, 0, -12, 34).Sq(Tete, 0.12f)
		.At(0.28f, Accelere).Pos(Racine, -6, 0, 0).Sq(Corps, -0.16f).Sq(Tete, 0)
		.At(0.46f).Face(Attaque).Rot(Corps, 18, 0, 6).Rot(Tete, -8, 0, 10).Sq(Corps, 0.04f).Pos(BrasD, 0, 4, 10).Pos(BrasG, 6, 0, 10)
		.Rest(0.86f).C };
	// Content de lui après un gros coup : menton levé, poing en l'air.
	B["fier"] = { FMaker().At(0.12f, Freine).Face(Content).Sq(Corps, -0.14f)
		.At(0.28f, Depasse).Sq(Corps, 0.14f).Rot(Corps, -16, 14, 0).Rot(Tete, -8, 10, 8).Pos(BrasG, 4, -14, 64).Pos(BrasD, 0, 10, 14)
		.At(0.44f).Pos(BrasG, 4, -10, 48).At(0.58f).Pos(BrasG, 4, -14, 66)
		.Rest(0.95f).C };
}
