// Console commands for tests that film the game off screen, at a fixed step, with numbers for every frame.
//
//   UnrealEditor.exe MyGame.uproject /Game/Maps/MyMap -game -RenderOffScreen -ResX=1280 -ResY=720 -benchmark -fps=30
//       -ExecCmds="Playbook.Move 1 0 2.5, Playbook.Film 4 walk"
//
// -benchmark -fps=30 makes every frame exactly 1/30 s of game time however slow the PC is: the film is exact and the
// numbers of two runs can be compared line by line. tools/film.ps1 runs it and joins the frames with ffmpeg.
//
// Playbook.Film <seconds> [name]  frames to Saved/Film/<name>/f_00001.png..., notes to Saved/Film/<name>.txt, then quits.
//   -PlaybookBones=pelvis,head,foot_l,foot_r   bones written per frame (component space, cm)
//   -PlaybookCurves=overlay_off                curves of the main anim instance written per frame
//   -PlaybookStay                              do not quit at the end
// Playbook.Move <forward> <right> <seconds>  holds the stick that way (relative to the view) for that long.

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "UnrealClient.h"
#include "PlaybookTest.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, GaspOverlayKit)

#if !UE_BUILD_SHIPPING
namespace
{
	TArray<FString> ListFromCommandLine(const TCHAR* Key, const TCHAR* Default)
	{
		FString Text = Default;
		FParse::Value(FCommandLine::Get(), Key, Text);
		TArray<FString> Out;
		Text.ParseIntoArray(Out, TEXT(","), true);
		return Out;
	}

	struct FFilm
	{
		TWeakObjectPtr<UWorld> World;
		FString Name;
		FString Folder;
		float Seconds = 4.f;
		int32 Frame = 0;
		double Start = -1.0;
		TArray<FString> Bones;
		TArray<FString> Curves;
		TArray<FString> Notes;
	};

	void FinishFilm(const TSharedRef<FFilm>& Film, const FString& Last)
	{
		Film->Notes.Add(Last);
		FFileHelper::SaveStringArrayToFile(Film->Notes, *(FPaths::ProjectSavedDir() / TEXT("Film") / (Film->Name + TEXT(".txt"))));
		if (!FParse::Param(FCommandLine::Get(), TEXT("PlaybookStay")))
		{
			FPlatformMisc::RequestExit(false);
		}
	}

	void RunFilm(const TArray<FString>& Args, UWorld* World)
	{
		TSharedRef<FFilm> Film = MakeShared<FFilm>();
		Film->World = World;
		Film->Seconds = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 4.f;
		Film->Name = Args.Num() > 1 ? Args[1] : TEXT("film");
		Film->Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Film") / Film->Name);
		Film->Bones = ListFromCommandLine(TEXT("PlaybookBones="), TEXT("pelvis,head,foot_l,foot_r"));
		Film->Curves = ListFromCommandLine(TEXT("PlaybookCurves="), TEXT(""));
		IFileManager::Get().DeleteDirectory(*Film->Folder, false, true);
		IFileManager::Get().MakeDirectory(*Film->Folder, true);

		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Film](float)
		{
			UWorld* World = Film->World.Get();
			if (!World)
			{
				FinishFilm(Film, TEXT("FAILED the world went away"));
				return false;
			}
			APlayerController* PC = World->GetFirstPlayerController();
			APawn* Character = PC ? PC->GetPawn() : nullptr;
			if (!Character)
			{
				if (World->GetTimeSeconds() > 20.0)
				{
					FinishFilm(Film, TEXT("FAILED no pawn after 20 s"));
					return false;
				}
				return true; // not possessed yet
			}
			PlaybookTest::IsolateFromDevices(PC);
			const double Now = World->GetTimeSeconds();
			if (Film->Start < 0.0)
			{
				Film->Start = Now;
				Film->Notes.Add(FString::Printf(TEXT("film %s: %.1f s, map %s"), *Film->Name, Film->Seconds, *World->GetMapName()));
			}
			const float T = static_cast<float>(Now - Film->Start);

			// The numbers of this frame: what a picture cannot tell (a hip 3 cm lower, a foot sliding 2 cm a frame).
			const ACharacter* AsCharacter = Cast<ACharacter>(Character);
			const USkeletalMeshComponent* Mesh = AsCharacter ? AsCharacter->GetMesh() : Character->FindComponentByClass<USkeletalMeshComponent>();
			FString Line = FString::Printf(TEXT("t %.3f speed %.0f"), T, Character->GetVelocity().Size2D());
			if (Mesh)
			{
				const float Floor = Character->GetActorLocation().Z - Character->GetSimpleCollisionHalfHeight();
				for (const FString& Bone : Film->Bones)
				{
					if (Mesh->GetBoneIndex(*Bone) == INDEX_NONE)
					{
						continue;
					}
					const FVector World3 = Mesh->GetBoneLocation(*Bone);
					const FVector Local = Mesh->GetComponentTransform().InverseTransformPosition(World3);
					Line += FString::Printf(TEXT(" | %s %.1f %.1f %.1f (%.1f over floor)"), *Bone, Local.X, Local.Y, Local.Z, World3.Z - Floor);
				}
				if (const UAnimInstance* Main = Mesh->GetAnimInstance())
				{
					for (const FString& Curve : Film->Curves)
					{
						Line += FString::Printf(TEXT(" | %s %.2f"), *Curve, Main->GetCurveValue(*Curve));
					}
					if (const UAnimMontage* Montage = Main->GetCurrentActiveMontage())
					{
						Line += FString::Printf(TEXT(" | montage %s at %.2f"), *Montage->GetName(), Main->Montage_GetPosition(Montage));
					}
				}
				if (const UAnimInstance* Post = Mesh->GetPostProcessInstance())
				{
					Line += FString::Printf(TEXT(" | post-process %s"), *Post->GetClass()->GetName());
				}
			}
			Film->Notes.Add(Line);

			++Film->Frame;
			FScreenshotRequest::RequestScreenshot(Film->Folder / FString::Printf(TEXT("f_%05d.png"), Film->Frame), false, false);
			if (T >= Film->Seconds)
			{
				FinishFilm(Film, FString::Printf(TEXT("OK %d frames in %s"), Film->Frame, *Film->Folder));
				return false;
			}
			return true;
		}));
	}

	void RunMove(const TArray<FString>& Args, UWorld* World)
	{
		const FVector2D Stick(Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.f, Args.Num() > 0 ? FCString::Atof(*Args[0]) : 1.f);
		const float Seconds = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 1.f;
		TWeakObjectPtr<UWorld> WeakWorld = World;
		TSharedRef<double> Until = MakeShared<double>(-1.0);
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakWorld, Stick, Seconds, Until](float)
		{
			UWorld* Current = WeakWorld.Get();
			APlayerController* PC = Current ? Current->GetFirstPlayerController() : nullptr;
			APawn* Pawn = PC ? PC->GetPawn() : nullptr;
			if (!Pawn)
			{
				return Current != nullptr;
			}
			if (*Until < 0.0)
			{
				*Until = Current->GetTimeSeconds() + Seconds;
			}
			if (Current->GetTimeSeconds() >= *Until)
			{
				return false;
			}
			const FRotator Yaw(0.f, PC->GetControlRotation().Yaw, 0.f);
			Pawn->AddMovementInput(Yaw.RotateVector(FVector::ForwardVector), Stick.Y);
			Pawn->AddMovementInput(Yaw.RotateVector(FVector::RightVector), Stick.X);
			return true;
		}));
	}

	FAutoConsoleCommandWithWorldAndArgs GFilmCommand(
		TEXT("Playbook.Film"),
		TEXT("Playbook.Film <seconds> [name]: one screenshot and one line of numbers per frame to Saved/Film, then quit."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunFilm));

	FAutoConsoleCommandWithWorldAndArgs GMoveCommand(
		TEXT("Playbook.Move"),
		TEXT("Playbook.Move <forward> <right> <seconds>: holds the player's stick that way, relative to the view."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunMove));
}
#endif
