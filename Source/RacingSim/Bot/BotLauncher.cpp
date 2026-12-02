#include "Bot/BotLauncher.h"

#include "Bot/BotProtocol.h"
#include "Bot/PolicyBot.h"
#include "Async/Async.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Base64.h"
#include "Misc/Paths.h"

namespace
{
	FString Extension(const FString& File) { return FPaths::GetExtension(File).ToLower(); }

	/** "python" if it runs, else the "py" launcher. */
	FString FindPython()
	{
		for (const TCHAR* Exe : { TEXT("python"), TEXT("py") })
		{
			int32 Code = -1;
			FString Out, Err;
			if (FPlatformProcess::ExecProcess(Exe, TEXT("--version"), &Code, &Out, &Err) && Code == 0) return Exe;
		}
		return TEXT("python");
	}
}

FBotLauncher& FBotLauncher::Get()
{
	static FBotLauncher Instance;
	return Instance;
}

bool FBotLauncher::Supported(const FString& File)
{
	const FString E = Extension(File);
	return E == TEXT("py") || E == TEXT("json") || E == TEXT("exe") || E == TEXT("bat") || E == TEXT("cmd") || E == TEXT("jar");
}

bool FBotLauncher::Launch(const FString& File, FBotServer* Server, FString& Error)
{
	Stop();
	const FString E = Extension(File);
	if (E == TEXT("json"))
	{
		Policy = FPolicyBot::Load(File, Error);
		if (!Policy) return false;
		TSharedPtr<FPolicyBot> P = Policy;
		Local = MakeShared<FBotConnection>([P](const FString& Line) { return P->Respond(Line); }, TEXT("Neural"));
		ChosenFile = File;
		return true;
	}
	if (!Server)
	{
		Error = TEXT("no bot server");
		return false;
	}
	FString Exe, Params;
	const FString Quoted = TEXT("\"") + FPaths::ConvertRelativePathToFull(File) + TEXT("\"");
	const FString Port = FString::Printf(TEXT(" --port %d"), Server->GetPort());
	if (E == TEXT("py")) { Exe = FindPython(); Params = Quoted + Port; }
	else if (E == TEXT("jar")) { Exe = TEXT("java"); Params = TEXT("-jar ") + Quoted + Port; }
	else if (E == TEXT("bat") || E == TEXT("cmd")) { Exe = TEXT("cmd.exe"); Params = TEXT("/c \"") + Quoted + Port + TEXT("\""); }
	else if (E == TEXT("exe")) { Exe = FPaths::ConvertRelativePathToFull(File); Params = Port.TrimStart(); }
	else
	{
		Error = TEXT("not a bot file (.py, .json, .exe, .bat, .cmd or .jar)");
		return false;
	}
	FPlatformMisc::SetEnvironmentVar(TEXT("RACINGSIM_BOTS"), *FString::FromInt(Server->GetPort()));
	FPlatformMisc::SetEnvironmentVar(TEXT("PYTHONUNBUFFERED"), TEXT("1"));
	IdBefore = Server->LastId();
	const FString Dir = FPaths::GetPath(FPaths::ConvertRelativePathToFull(File));
	Proc = FPlatformProcess::CreateProc(*Exe, *Params, false, true, true, nullptr, 0, *Dir, nullptr);
	if (!Proc.IsValid())
	{
		Error = FString::Printf(TEXT("cannot start %s"), *Exe);
		return false;
	}
	ChosenFile = File;
	LastError.Reset();
	UE_LOG(LogTemp, Display, TEXT("Bot file %s: %s %s"), *File, *Exe, *Params);
	return true;
}

void FBotLauncher::Relaunch(FBotServer* Server)
{
	if (!HasFile() || InProcess()) return;
	const FString File = ChosenFile;
	const int32 KeepSlot = Slot;
	FString Error;
	if (!Launch(File, Server, Error))
	{
		ChosenFile = File;
		LastError = Error;
	}
	Slot = KeepSlot;
}

void FBotLauncher::Stop()
{
	if (Local) Local->Close();
	Local.Reset();
	Policy.Reset();
	if (Proc.IsValid())
	{
		if (FPlatformProcess::IsProcRunning(Proc)) FPlatformProcess::TerminateProc(Proc, true);
		FPlatformProcess::CloseProc(Proc);
		Proc.Reset();
	}
	ChosenFile.Reset();
	LastError.Reset();
}

TSharedPtr<FBotConnection> FBotLauncher::Connection(const FBotServer* Server) const
{
	if (!HasFile()) return nullptr;
	if (Local) return Local;
	if (!Server) return nullptr;
	for (const TSharedPtr<FBotConnection>& C : Server->Ready()) if (C->Id() > IdBefore) return C;
	return nullptr;
}

FString FBotLauncher::Status(const FBotServer* Server) const
{
	if (!HasFile()) return FString();
	if (const TSharedPtr<FBotConnection> C = Connection(Server)) return TEXT("connected as ") + C->Name();
	if (!LastError.IsEmpty()) return LastError;
	FProcHandle P = Proc;
	if (P.IsValid() && !FPlatformProcess::IsProcRunning(P))
	{
		int32 Code = 0;
		FPlatformProcess::GetProcReturnCode(P, &Code);
		return FString::Printf(TEXT("stopped (exit code %d)"), Code);
	}
	return TEXT("starting...");
}

void FBotLauncher::Browse()
{
	if (Browsing.IsValid()) return;
	FString Dir = HasFile() ? FPaths::GetPath(ChosenFile) : FString();
	Dir.ReplaceInline(TEXT("'"), TEXT("''"));
	const FString Script = FString::Join(TArray<FString>{
		TEXT("Add-Type -AssemblyName System.Windows.Forms"),
		TEXT("[Console]::OutputEncoding = [System.Text.Encoding]::UTF8"),
		TEXT("$owner = New-Object System.Windows.Forms.Form -Property @{TopMost = $true; ShowInTaskbar = $false}"),
		TEXT("$d = New-Object System.Windows.Forms.OpenFileDialog"),
		TEXT("$d.Title = 'Choose a bot to race'"),
		TEXT("$d.Filter = 'Bots (*.py;*.json;*.exe;*.bat;*.cmd;*.jar)|*.py;*.json;*.exe;*.bat;*.cmd;*.jar|All files (*.*)|*.*'"),
		TEXT("$d.InitialDirectory = '") + Dir + TEXT("'"),
		TEXT("if ($d.ShowDialog($owner) -eq [System.Windows.Forms.DialogResult]::OK) { [Console]::Out.Write($d.FileName) }") }, TEXT("\n"));
	// -EncodedCommand takes the script as base64 of UTF-16LE
	TArray<uint8> Bytes;
	for (TCHAR C : Script) { Bytes.Add((uint8)(C & 0xFF)); Bytes.Add((uint8)((C >> 8) & 0xFF)); }
	const FString Params = TEXT("-NoProfile -STA -NonInteractive -WindowStyle Hidden -EncodedCommand ") + FBase64::Encode(Bytes);
	Browsing = Async(EAsyncExecution::Thread, [Params]()
	{
		int32 Code = -1;
		FString Out, Err;
		FPlatformProcess::ExecProcess(TEXT("powershell.exe"), *Params, &Code, &Out, &Err);
		return Out.TrimStartAndEnd();
	});
}

bool FBotLauncher::PollBrowse(FString& OutFile)
{
	if (!Browsing.IsValid() || !Browsing.IsReady()) return false;
	OutFile = Browsing.Get();
	Browsing.Reset();
	return true;
}
