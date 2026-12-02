#pragma once

#include "CoreMinimal.h"

class FJsonObject;

/**
 * A trained driver (policy.json from the Java repository's tools/train/train_ppo.py) run inside
 * the game, with no Python (port of com.racingsim.bot.PolicyBot): the same observation as
 * racingsim_env.observe and the same forward pass (tanh hidden layers, a linear output clipped to
 * -1..1) giving [steer, pedal]. It answers each state message at once (see FBotConnection's local
 * connections), so it drives with no delay, as it was trained.
 */
class RACINGSIM_API FPolicyBot
{
public:
	static constexpr int32 ObsSize = 14 + 20 * 3 + 19 + 8 * 4;

	/** Null (and Error set) if the file is not a policy. */
	static TSharedPtr<FPolicyBot> Load(const FString& File, FString& Error);

	/** The control line answering a state line, or "" for any other message. */
	FString Respond(const FString& Line) const;

	/** racingsim_env.observe: the state as ObsSize numbers, each clamped to -5..5. */
	static void Observe(const FJsonObject& State, TArray<double>& Out);
	/** The forward pass: X (ObsSize numbers) to [steer, pedal]. */
	void Act(const TArray<double>& X, double& Steer, double& Pedal) const;

private:
	struct FLayer
	{
		TArray<TArray<double>> W;
		TArray<double> B;
		bool bTanh = false;
	};
	TArray<FLayer> Layers;
};
