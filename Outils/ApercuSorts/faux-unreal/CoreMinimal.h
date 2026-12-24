// Juste ce qu'il faut d'Unreal pour compiler les tables de sorts (ArcAbilities.cpp, ArcUpgrades.cpp) sans le moteur.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

using uint8 = std::uint8_t; using int32 = std::int32_t; using uint32 = std::uint32_t;
using TCHAR = char;
#define TEXT(X) X
#define PI 3.1415926535f
#define INDEX_NONE (-1)
#define UENUM(...)
#define USTRUCT(...)
#define UMETA(...)
#define GENERATED_BODY()
template <class T> using TFunction = std::function<T>;
template <class T> std::remove_reference_t<T>&& MoveTemp(T&& X) { return static_cast<std::remove_reference_t<T>&&>(X); }

struct FMath
{
	template <class T> static T Min(T A, T B) { return A < B ? A : B; }
	template <class T> static T Max(T A, T B) { return A > B ? A : B; }
	static float RoundToFloat(float X) { return std::floor(X + 0.5f); }
	static int32 CeilToInt32(float X) { return int32(std::ceil(X)); }
	static bool IsNearlyEqual(float A, float B, float E = 1e-4f) { return std::fabs(A - B) <= E; }
	static float FRand() { return float(std::rand()) / (float(RAND_MAX) + 1.f); }
	static int32 RandRange(int32 A, int32 B) { return B <= A ? A : A + int32(FRand() * (B - A + 1)); }
};

template <class T> struct TArray : std::vector<T>
{
	using V = std::vector<T>; using V::V;
	int32 Num() const { return int32(V::size()); }
	int32 Add(const T& X) { V::push_back(X); return Num() - 1; }
	void SetNum(int32 N) { V::resize(N); }
	void Reset() { V::clear(); }
	bool IsValidIndex(int32 I) const { return I >= 0 && I < Num(); }
	bool Contains(const T& X) const { return std::find(V::begin(), V::end(), X) != V::end(); }
	void Insert(const T& X, int32 I) { V::insert(V::begin() + I, X); }
	void RemoveAt(int32 I) { V::erase(V::begin() + I); }
	void Remove(const T& X) { V::erase(std::remove(V::begin(), V::end(), X), V::end()); }
	template <class P> void RemoveAll(P Pred) { V::erase(std::remove_if(V::begin(), V::end(), Pred), V::end()); }
	template <class P> const T* FindByPredicate(P Pred) const { auto I = std::find_if(V::begin(), V::end(), Pred); return I == V::end() ? nullptr : &*I; }
	template <class P> int32 IndexOfByPredicate(P Pred) const { auto I = std::find_if(V::begin(), V::end(), Pred); return I == V::end() ? INDEX_NONE : int32(I - V::begin()); }
	template <class P> bool ContainsByPredicate(P Pred) const { return FindByPredicate(Pred) != nullptr; }
};

struct FString
{
	std::string S;
	FString() {}
	FString(const char* X) : S(X) {}
	const char* operator*() const { return S.c_str(); }
	bool IsEmpty() const { return S.empty(); }
	template <class... A> static FString Printf(const char* F, A... Args) { char B[512]; std::snprintf(B, sizeof B, F, Args...); return B; }
	FString Replace(const char* A, const char* B) const { std::string R = S; size_t P = R.find(A); if (P != std::string::npos) R.replace(P, std::string(A).size(), B); return R.c_str(); }
	void Reset() { S.clear(); }
	void ParseIntoArray(TArray<FString>& Out, const char* Sep) const
	{
		Out.Reset(); size_t From = 0;
		while (From <= S.size()) { size_t To = std::min(S.find(Sep, From), S.size()); if (To > From) Out.Add(S.substr(From, To - From).c_str()); From = To + 1; }
	}
	friend FString operator+(const FString& A, const FString& B) { return (A.S + B.S).c_str(); }
	bool operator==(const FString& O) const { return S == O.S; }
};

struct FName
{
	std::string S;
	FName() {}
	FName(const char* X) : S(X) {}
	bool IsNone() const { return S.empty(); }
	FString ToString() const { return S.c_str(); }
	bool operator==(const FName& O) const { return S == O.S; }
	bool operator<(const FName& O) const { return S < O.S; }
};

inline const FName NAME_None{};
struct FColor { uint8 R, G, B; FColor(uint8 r, uint8 g, uint8 b) : R(r), G(g), B(b) {} };
struct FLinearColor
{
	float R = 0, G = 0, B = 0, A = 1;
	FLinearColor() {}
	FLinearColor(float r, float g, float b, float a = 1) : R(r), G(g), B(b), A(a) {}
	static FLinearColor FromSRGBColor(FColor C) { return { C.R / 255.f, C.G / 255.f, C.B / 255.f }; }
	static const FLinearColor White;
};
inline const FLinearColor FLinearColor::White{ 1, 1, 1 };
struct FVector { float X = 0, Y = 0, Z = 0; static const FVector ZeroVector; };
inline const FVector FVector::ZeroVector{};
struct FRotator { float Pitch = 0, Yaw = 0, Roll = 0; };
