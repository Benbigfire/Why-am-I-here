// L'arbre de compétences de l'Ouest : quatre voies, six étapes chacune. Sans Unreal, vérifié par Outils/VerifArbre.
//
// Décidé par Benjamin (30 décembre) : la tour garde ses classes et ses cartes ; dès l'Ouest, seul, un niveau donne un point.
// On finit une seule voie, on en touche une deuxième jusqu'à la moitié : il faut s'orienter vers un archétype, pas tout mélanger.
//
//   étape   0 sort   1 passif   2 sort   (moitié : un passif pour explorer, offert)   3 au choix   4 passif   5 grand pouvoir
//
// Les noms des sorts et des améliorations sont ceux d'ArcAbilities.cpp et d'ArcUpgrades.cpp.
#pragma once

namespace ArcArbre
{
	enum EVoie { Orage, Brasier, Melee, Troupe, NumVoies };
	constexpr int Steps = 6;
	constexpr int Half = 3;      // la deuxième voie s'arrête là
	constexpr int MaxVoies = 2;  // voies où l'on peut mettre des points
	constexpr int Tiles = 7;     // cases d'une voie à l'écran : l'étape 3 en a deux
	constexpr int NumNodes = NumVoies * Tiles;

	enum EKind { Sort, Passif, Choix, Pouvoir };

	/** Une case de l'écran. Tile : 0, 1, 2, puis 3 et 4 (le choix), 5, 6. */
	struct FNode { const char* Id; EKind Kind; const char* Name; const char* Text; const char* Icon; };
	struct FVoie { const char* Id; const char* Name; float R, G, B; FNode Node[Tiles]; const char* Explore; const char* ExploreText; };

	constexpr int StepOf(int Tile) { return Tile <= 3 ? Tile : Tile - 1; }
	constexpr int ForkOf(int Tile) { return Tile == 4 ? 1 : 0; }
	constexpr int TileOf(int Step, int Fork) { return Step < 3 ? Step : Step == 3 ? 3 + Fork : Step + 1; }

	inline const FVoie& Voie(int V)
	{
		static const FVoie All[NumVoies] = {
			{ "orage", "L'orage", 0.22f, 0.55f, 1.f, {
				{ "chaine", Sort, "", "", "" },
				{ "conducteur", Passif, "Conducteur", "Ta foudre passe à tous les ennemis qui ont les pieds dans l'eau.", "T_Amel_surcharge" },
				{ "orage", Sort, "", "", "" },
				{ "arc_fourchu", Choix, "", "", "" },
				{ "deluge", Choix, "", "", "" },
				{ "apres_pluie", Passif, "Après la pluie", "Après un combo eau et foudre, un autre de tes sorts est prêt tout de suite.", "T_Amel_nuage_chasseur" },
				{ "oeil", Pouvoir, "L'œil de la tempête", "Tu deviens la tempête : le nuage te suit et la foudre tombe sur tout ce qui approche.", "T_Amel_nuage_fidele" } },
				"Le nuage-monture", "Hors combat, tu cours sur un petit nuage, bien plus vite." },
			{ "brasier", "Le brasier", 1.f, 0.42f, 0.08f, {
				{ "boule_feu", Sort, "", "", "" },
				{ "trainee", Passif, "Traînée de poudre", "Un ennemi qui meurt en feu allume ses voisins.", "T_Amel_detonateur" },
				{ "huile", Sort, "", "", "" },
				{ "eclats_feu", Choix, "", "", "" },
				{ "sol_ardent", Choix, "", "", "" },
				{ "retour_flamme", Passif, "Retour de flamme", "Un combo huile et feu te rend de la vie.", "T_Amel_cracheur_feu" },
				{ "volcan", Pouvoir, "Le volcan", "Un volcan sort de terre, et sa lave court vers les ennemis.", "T_Amel_meteore" } },
				"La petite flamme", "Une flamme vivante te suit et court vers les cachettes." },
			{ "melee", "La mêlée", 0.92f, 0.16f, 0.13f, {
				{ "charge", Sort, "", "", "" },
				{ "lancee", Passif, "Sur ma lancée", "Chaque ennemi touché te rend plus rapide un moment.", "T_Amel_elan" },
				{ "tourbillon", Sort, "", "", "" },
				{ "belier", Choix, "", "", "" },
				{ "tempete_lames", Choix, "", "", "" },
				{ "dur_cuire", Passif, "Dur à cuire", "Quand tu es presque mort, tes coups te soignent.", "T_Amel_bastion" },
				{ "boule_pate", Pouvoir, "La boule de pâte", "Tu roules en boule, les ennemis se collent dessus, puis tout explose.", "T_Amel_seisme" } },
				"Rien ne m'arrête", "Tu défonces les caisses en courant, et elles donnent plus de pâte." },
			{ "troupe", "La troupe", 0.2f, 0.78f, 0.34f, {
				{ "relever", Sort, "", "", "" },
				{ "meute", Passif, "La meute", "Plus tu as de serviteurs, plus ils frappent fort.", "T_Amel_ralliement" },
				{ "danse_macabre", Sort, "", "", "" },
				{ "legion", Choix, "", "", "" },
				{ "archers_os", Choix, "", "", "" },
				{ "rien_perd", Passif, "Rien ne se perd", "Un serviteur qui tombe explose sur les ennemis.", "T_Amel_eclats_os" },
				{ "colosse", Pouvoir, "Le colosse", "Tes morts se collent en un géant. Plus ils sont nombreux, plus il est gros.", "T_Amel_heros_dechu" } },
				"Le petit mort", "Un petit mort te suit, et ramasse des pièces et de la pâte." } };
		return All[V < 0 || V >= NumVoies ? 0 : V];
	}

	constexpr int Leave = 999;   // la case « Fermer »

	/** À la manette : la case suivante. Dy 1 : vers le haut. Après les cases de l'arbre viennent les Bench sorts en réserve, tout en bas. */
	inline int Walk(int At, int Dx, int Dy, int Bench)
	{
		if (At >= NumNodes + Bench || At < 0) At = 0;
		if (At >= NumNodes)
		{
			if (Dy > 0) return (NumVoies - 1) * Tiles;
			return NumNodes + (At - NumNodes + Dx + Bench) % Bench;
		}
		int V = At / Tiles, Step = StepOf(At % Tiles), Fork = ForkOf(At % Tiles);
		if (Dx != 0)
		{
			if (Step == Half && Fork != (Dx > 0)) return V * Tiles + TileOf(Step, Dx > 0);
			V = (V + Dx + NumVoies) % NumVoies;
			return V * Tiles + TileOf(Step, Step == Half && Dx < 0);
		}
		if (Dy < 0 && Step == 0) return Bench > 0 ? NumNodes : At;
		Step += Dy > 0 ? 1 : Dy < 0 ? -1 : 0;
		return V * Tiles + TileOf(Step >= Steps ? Steps - 1 : Step, 0);
	}

	/** Ce qu'il a déjà par sa classe, par voie : ces sorts ne coûtent pas de point. */
	struct FOwned { bool Spell[NumVoies][2] = {}; }; // étapes 0 et 2

	struct FTree
	{
		int Done[NumVoies] = {}; // étapes payées
		int Fork[NumVoies] = {}; // le choix de l'étape 3
		int Points = 0;

		bool Any() const { for (int V = 0; V < NumVoies; ++V) if (Done[V] > 0) return true; return Points > 0; }
		int Touched() const { int N = 0; for (int V = 0; V < NumVoies; ++V) N += Done[V] > 0; return N; }
		/** La voie qu'il finira, -1 tant qu'il n'a pas passé la moitié d'une voie. */
		int Main() const { for (int V = 0; V < NumVoies; ++V) if (Done[V] > Half) return V; return -1; }

		/** Étapes acquises, avec les sorts qu'il savait déjà. */
		int Have(int V, const FOwned& O) const
		{
			int D = Done[V];
			if (D == 0 && O.Spell[V][0]) D = 1;
			if (D == 2 && O.Spell[V][1]) D = 3;
			return D;
		}
		/** Peut-on un jour prendre cette étape, sans compter les points ni l'ordre ? */
		bool Open(int V, int Step) const
		{
			if (Done[V] == 0 && Touched() >= MaxVoies) return false;
			return Step < Half || Main() < 0 || Main() == V;
		}
		bool CanTake(int V, int Step, const FOwned& O) const
		{
			return V >= 0 && V < NumVoies && Points > 0 && Step == Have(V, O) && Step < Steps && Open(V, Step);
		}
		bool AnyTake(const FOwned& O) const { for (int V = 0; V < NumVoies; ++V) if (CanTake(V, Have(V, O), O)) return true; return false; }
		bool Take(int V, int Step, int InFork, const FOwned& O)
		{
			if (!CanTake(V, Step, O)) return false;
			--Points;
			Done[V] = Step + 1;
			if (Step == Half) Fork[V] = InFork != 0;
			return true;
		}

		// ----- Ce que ça donne -----
		bool Has(int V, int Step) const { return Done[V] > Step; }
		/** Le passif pour explorer, offert à la moitié ; il faut avoir mis au moins un point dans la voie. */
		bool Explores(int V, const FOwned& O) const { return Done[V] > 0 && Have(V, O) >= Half; }

		/** Une sauvegarde abîmée ou modifiée revient à quelque chose de permis. */
		void Mend()
		{
			int Used = 0, Long = -1;
			for (int V = 0; V < NumVoies; ++V)
			{
				Done[V] = Done[V] < 0 ? 0 : Done[V] > Steps ? Steps : Done[V];
				Fork[V] = Fork[V] != 0;
				if (Done[V] > 0 && ++Used > MaxVoies) Done[V] = 0;
				if (Done[V] > Half) { if (Long >= 0) Done[V] = Half; else Long = V; }
			}
			Points = Points < 0 ? 0 : Points > 99 ? 99 : Points;
		}
	};

	// ------------------------------------------------------------------------------------------------
	// Les passifs. Tout ce qui se règle est ici.
	// ------------------------------------------------------------------------------------------------
	constexpr float WetReach = 900.f;      // Conducteur : jusqu'où la foudre court dans l'eau
	constexpr float WetPart = 0.6f;        // part du coup
	constexpr float WetAgain = 0.35f;      // secondes entre deux passages
	constexpr float RainAgain = 5.f;       // Après la pluie : au plus une fois toutes les 5 s
	constexpr float TrailReach = 340.f;    // Traînée de poudre
	constexpr float TrailBurn = 4.f;
	constexpr float FlameHeal = 0.08f;     // Retour de flamme : part de la vie
	constexpr float RushEach = 0.06f;      // Sur ma lancée : vitesse par ennemi touché
	constexpr float RushMost = 0.3f;
	constexpr float RushTime = 3.f;
	constexpr float ToughAt = 0.35f;       // Dur à cuire : sous cette part de vie
	constexpr float ToughHeal = 0.22f;     // part des dégâts rendue en vie
	constexpr float CloseBy = 330.f;       // un coup de près
	constexpr float PackEach = 0.08f;      // La meute, par serviteur après le premier
	constexpr float PackMost = 0.4f;
	constexpr float BoneReach = 230.f;     // Rien ne se perd
	constexpr float BoneDamage = 26.f;

	inline float RushSpeed(int Hits) { const float S = Hits * RushEach; return 1.f + (S > RushMost ? RushMost : S); }
	inline float PackPower(int Servants) { const float P = (Servants - 1) * PackEach; return 1.f + (P < 0.f ? 0.f : P > PackMost ? PackMost : P); }

	// ----- Explorer -----
	constexpr float RideSpeed = 1.6f;      // le nuage-monture
	constexpr float RideAfter = 0.7f;      // secondes de course avant qu'il arrive
	constexpr float RideHigh = 34.f;       // cm au-dessus du sol : il passe sous les portes (2,40 m)
	constexpr float FlameSees = 1700.f;    // la petite flamme sent une cachette à cette distance
	constexpr float FlameFound = 190.f;    // on y est : elle se calme
	constexpr float PetSees = 1500.f;      // le petit mort voit une boule de pâte
	constexpr float PetCoinEvery = 40.f;   // secondes de marche entre deux trouvailles
	constexpr int PetCoins = 2;
	constexpr float CrateSpeed = 330.f;    // il faut vraiment courir
	constexpr float ExtraClay = 0.35f;     // chance d'une boule de plus par caisse

	// ------------------------------------------------------------------------------------------------
	// Les grands pouvoirs
	// ------------------------------------------------------------------------------------------------
	constexpr float PerCombo = 0.17f;      // ce que rend un combo de la voie : six combos
	constexpr float PerHit = 0.028f;       // un coup de près (mêlée)
	constexpr float PerBite = 0.022f;      // un coup de serviteur (troupe)
	constexpr float PerKill = 0.03f;       // toutes les voies : jamais bloqué sans ses combos

	constexpr float EyeTime = 8.f;         // l'œil de la tempête
	constexpr float EyeEvery = 0.32f;
	constexpr float EyeReach = 640.f;
	constexpr float EyeDamage = 24.f;
	constexpr float EyeSpeed = 1.2f;
	constexpr float EyeHigh = 300.f;       // hauteur du nuage, sans plafond

	constexpr float VolcanoRise = 0.8f;
	constexpr float VolcanoTime = 8.f;
	constexpr float VolcanoReach = 1000.f;
	constexpr float VolcanoHigh = 240.f;
	constexpr float LavaStep = 85.f;       // une coulée avance de tant
	constexpr float LavaEvery = 0.13f;
	constexpr float LavaRadius = 95.f;
	constexpr float LavaDamage = 15.f;     // à chaque pas de la coulée
	constexpr int LavaRuns = 3;            // coulées en même temps
	constexpr int LavaPools = 42;          // flaques dessinées au plus

	constexpr float BallTime = 6.f;        // la boule de pâte
	constexpr float BallStart = 62.f;      // rayon
	constexpr float BallMost = 125.f;      // jamais plus de 2,50 m de haut
	constexpr float BallEach = 9.f;        // par ennemi collé
	constexpr int BallHolds = 8;
	constexpr float BallSpeed = 1.45f;
	constexpr float BallHurt = 0.35f;      // part des dégâts reçus
	constexpr float BallTouch = 22.f;
	constexpr float BallBlast = 60.f;      // et 12 de plus par ennemi collé
	constexpr float BallReach = 330.f;

	constexpr float GiantTime = 18.f;      // le colosse
	constexpr int GiantAlone = 2;          // sans serviteur, il compte comme deux
	constexpr float GiantWait = 0.7f;      // le temps que les morts se collent

	inline float BallRadius(int Stuck) { const float R = BallStart + Stuck * BallEach; return R > BallMost ? BallMost : R; }
	inline float BallPower(int Stuck) { return BallBlast + 12.f * Stuck; }

	/** Taille du colosse : Body est la hauteur du modèle à la taille 1, Room la hauteur sous plafond (0 : dehors). */
	inline float GiantSize(int Servants, float Body, float Room)
	{
		const int N = Servants < GiantAlone ? GiantAlone : Servants > 10 ? 10 : Servants;
		const float Want = 0.85f + 0.07f * N;
		if (Room <= 0.f || Body <= 0.f) return Want;
		const float Fits = (Room - 25.f) / Body;
		return Want < Fits ? Want : Fits < 0.4f ? 0.4f : Fits;
	}
	inline float GiantPower(int Servants) { return 1.f + 0.12f * (Servants < GiantAlone ? GiantAlone : Servants > 10 ? 10 : Servants); }
	/** Hauteur d'une chose suspendue (le nuage) sous un plafond. */
	inline float Under(float Want, float Room, float Thick) { return Room > 0.f && Want > Room - Thick ? Room - Thick : Want; }
	inline float Charged(float Now, float More) { const float C = Now + More; return C > 1.f ? 1.f : C; }
}
