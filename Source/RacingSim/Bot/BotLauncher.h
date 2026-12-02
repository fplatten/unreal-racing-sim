#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformProcess.h"
#include "Async/Future.h"

class FBotConnection;
class FBotServer;
class FPolicyBot;

/**
 * The bot chosen from a file on the race menu's BOT DRIVER row (port of
 * com.racingsim.bot.BotLauncher). The game starts it and it races like any other bot:
 *   .py                  run with Python (python, else the py launcher)
 *   .json                a trained policy, run inside the game by FPolicyBot (no Python)
 *   .exe, .bat / .cmd, .jar   run as they are (.jar with java -jar)
 * A program gets --port <port> and RACINGSIM_BOTS=<port> and connects to the bot server.
 *
 * One for the whole game (Get()): it outlives the game mode, so the choice survives the level
 * reload a change of track makes (Relaunch() starts the program again for the new bot server).
 */
class RACINGSIM_API FBotLauncher
{
public:
	static FBotLauncher& Get();
	static bool Supported(const FString& File);

	/** Starts the bot in File (stopping the previous one). Server is needed for programs, not for .json. */
	bool Launch(const FString& File, FBotServer* Server, FString& Error);
	/** After a level reload: the program again, for the new bot server (a .json policy carries on). */
	void Relaunch(FBotServer* Server);
	/** Stops the bot (and anything it started) and forgets the file. */
	void Stop();

	bool HasFile() const { return !ChosenFile.IsEmpty(); }
	const FString& File() const { return ChosenFile; }
	/** A trained policy run in the game (it needs no bot server). */
	bool InProcess() const { return Local.IsValid(); }
	/** Where it races, kept with the file: 0 = your car, else a grid position; -1 unset. */
	int32 Slot = -1;

	/** Its connection once it has said hello, or null. */
	TSharedPtr<FBotConnection> Connection(const FBotServer* Server) const;
	/** A short status line for the menu. */
	FString Status(const FBotServer* Server) const;

	/** Opens the Windows file browser on its own thread (the game keeps running). */
	void Browse();
	bool IsBrowsing() const { return Browsing.IsValid(); }
	/** True once the browser has closed: OutFile is the chosen file, "" if cancelled. */
	bool PollBrowse(FString& OutFile);

private:
	FString ChosenFile;
	FProcHandle Proc;
	TSharedPtr<FBotConnection> Local;
	TSharedPtr<FPolicyBot> Policy;
	int32 IdBefore = 0;
	FString LastError;
	TFuture<FString> Browsing;
};
