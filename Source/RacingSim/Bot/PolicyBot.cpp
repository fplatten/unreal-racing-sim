#include "Bot/PolicyBot.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include <cmath>

TSharedPtr<FPolicyBot> FPolicyBot::Load(const FString& File, FString& Error)
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *File))
	{
		Error = TEXT("cannot read the file");
		return nullptr;
	}
	TSharedPtr<FJsonObject> Root;
	const TArray<TSharedPtr<FJsonValue>>* LayersJson = nullptr;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()
		|| !Root->TryGetArrayField(TEXT("layers"), LayersJson) || LayersJson->Num() == 0)
	{
		Error = TEXT("not a policy file (no \"layers\")");
		return nullptr;
	}
	TSharedPtr<FPolicyBot> P = MakeShared<FPolicyBot>();
	int32 Inputs = ObsSize;
	for (int32 K = 0; K < LayersJson->Num(); K++)
	{
		const TSharedPtr<FJsonObject> L = (*LayersJson)[K]->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Bias = nullptr;
		if (!L.IsValid() || !L->TryGetArrayField(TEXT("w"), Rows) || !L->TryGetArrayField(TEXT("b"), Bias) || Rows->Num() != Bias->Num())
		{
			Error = FString::Printf(TEXT("layer %d is not weights and biases"), K);
			return nullptr;
		}
		FLayer& Layer = P->Layers.AddDefaulted_GetRef();
		for (int32 R = 0; R < Rows->Num(); R++)
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = (*Rows)[R]->AsArray();
			if (Row.Num() != Inputs)
			{
				Error = FString::Printf(TEXT("layer %d expects %d inputs, not %d"), K, Row.Num(), Inputs);
				return nullptr;
			}
			TArray<double>& Out = Layer.W.AddDefaulted_GetRef();
			Out.Reserve(Row.Num());
			for (const TSharedPtr<FJsonValue>& V : Row) Out.Add(V->AsNumber());
			Layer.B.Add((*Bias)[R]->AsNumber());
		}
		FString Act;
		L->TryGetStringField(TEXT("act"), Act);
		Layer.bTanh = Act == TEXT("tanh");
		Inputs = Rows->Num();
	}
	if (Inputs != 2)
	{
		Error = FString::Printf(TEXT("the policy has %d outputs, not 2 (steer, pedal)"), Inputs);
		return nullptr;
	}
	return P;
}

namespace
{
	double Field(const FJsonObject& O, const TCHAR* K)
	{
		double V = 0.0;
		O.TryGetNumberField(K, V);
		return V;
	}
}

void FPolicyBot::Observe(const FJsonObject& St, TArray<double>& O)
{
	O.Reset(ObsSize);
	const TSharedPtr<FJsonObject> C = St.GetObjectField(TEXT("car"));
	double Redline = Field(*C, TEXT("redline"));
	if (Redline == 0.0) Redline = 12000.0;
	O.Add(Field(*C, TEXT("speed")) / 100);
	O.Add(Field(*C, TEXT("vLat")) / 10);
	O.Add(Field(*C, TEXT("yawRate")));
	O.Add(Field(*C, TEXT("headingErr")));
	O.Add(Field(*C, TEXT("d")) / 10);
	O.Add(Field(*C, TEXT("dRate")) / 10);
	O.Add(Field(*C, TEXT("gLat")) / 5);
	O.Add(Field(*C, TEXT("gLon")) / 5);
	O.Add(Field(*C, TEXT("slipFront")));
	O.Add(Field(*C, TEXT("slipRear")));
	O.Add(Field(*C, TEXT("wheelsOnTrack")) / 4);
	O.Add(Field(*C, TEXT("draft")));
	O.Add(Field(*C, TEXT("rpm")) / Redline);
	O.Add(Field(*C, TEXT("gear")) / 8);
	for (const TSharedPtr<FJsonValue>& A : St.GetArrayField(TEXT("ahead")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = A->AsArray();
		O.Add(Row[1]->AsNumber() * 100);
		O.Add(Row[2]->AsNumber() / 20);
		O.Add(Row[3]->AsNumber() / 20);
	}
	for (const TSharedPtr<FJsonValue>& R : St.GetArrayField(TEXT("rays"))) O.Add(R->AsNumber() / 200);
	const TArray<TSharedPtr<FJsonValue>>& Opp = St.GetArrayField(TEXT("opponents"));
	for (int32 K = 0; K < 8; K++)
	{
		if (K < Opp.Num())
		{
			const TSharedPtr<FJsonObject> P = Opp[K]->AsObject();
			O.Add(Field(*P, TEXT("ds")) / 200);
			O.Add(Field(*P, TEXT("dd")) / 10);
			O.Add(Field(*P, TEXT("relSpeed")) / 20);
			O.Add(1.0);
		}
		else
		{
			O.Add(0.0); O.Add(0.0); O.Add(0.0); O.Add(0.0);
		}
	}
	for (double& V : O) V = FMath::Clamp(V, -5.0, 5.0);
}

void FPolicyBot::Act(const TArray<double>& In, double& Steer, double& Pedal) const
{
	TArray<double> X = In, Y;
	for (const FLayer& L : Layers)
	{
		Y.SetNumUninitialized(L.W.Num());
		for (int32 R = 0; R < L.W.Num(); R++)
		{
			const TArray<double>& W = L.W[R];
			double S = 0.0;
			for (int32 C = 0; C < W.Num(); C++) S += W[C] * X[C];
			S += L.B[R];
			Y[R] = L.bTanh ? std::tanh(S) : S;
		}
		Swap(X, Y);
	}
	Steer = FMath::Clamp(X[0], -1.0, 1.0);
	Pedal = FMath::Clamp(X[1], -1.0, 1.0);
}

FString FPolicyBot::Respond(const FString& Line) const
{
	if (!Line.StartsWith(TEXT("{\"type\":\"state\""))) return FString();
	TSharedPtr<FJsonObject> St;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Line), St) || !St.IsValid()) return FString();
	const int64 Tick = (int64)Field(*St, TEXT("tick"));
	double Steer = 0.0, Throttle = 0.0, Brake = 1.0;
	FString Phase;
	const TSharedPtr<FJsonObject>* Race = nullptr;
	if (St->TryGetObjectField(TEXT("race"), Race)) (*Race)->TryGetStringField(TEXT("phase"), Phase);
	if (Phase != TEXT("lights"))
	{
		TArray<double> Obs;
		Observe(*St, Obs);
		double Pedal;
		Act(Obs, Steer, Pedal);
		Throttle = FMath::Max(Pedal, 0.0);
		Brake = FMath::Max(-Pedal, 0.0);
	}
	// full precision, as the Python SDK sends it
	return FString::Printf(TEXT("{\"type\":\"control\",\"tick\":%lld,\"steer\":%.17g,\"throttle\":%.17g,\"brake\":%.17g,\"shift\":0}"),
		(long long)Tick, Steer, Throttle, Brake);
}
