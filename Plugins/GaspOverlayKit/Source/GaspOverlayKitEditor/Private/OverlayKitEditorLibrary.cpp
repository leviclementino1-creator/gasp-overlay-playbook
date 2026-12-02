#include "OverlayKitEditorLibrary.h"

#include "OverlayAnimInstance.h"

#include "AnimGraphNode_ApplyAdditive.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_LinkedInputPose.h"
#include "AnimGraphNode_MakeDynamicAdditive.h"
#include "AnimGraphNode_Root.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_SequenceEvaluator.h"
#include "AnimGraphNode_Slot.h"
#include "AnimGraphNode_TwoWayBlend.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Components/SceneComponent.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphSchema.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Exporters/Exporter.h"
#include "Factories/AnimBlueprintFactory.h"
#include "GameFramework/Actor.h"
#include "IAssetTools.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/StringOutputDevice.h"
#include "Modules/ModuleManager.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraParameterStore.h"
#include "NiagaraScript.h"
#include "NiagaraSystem.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, GaspOverlayKitEditor)

namespace
{
	/** The class itself plus every Blueprint-generated ancestor, stopping at the first native class. */
	TArray<UClass*> BlueprintChain(UClass* Class, bool bIncludeParents)
	{
		TArray<UClass*> Chain;
		for (UClass* Current = Class; Current; Current = Current->GetSuperClass())
		{
			Chain.Add(Current);
			if (!bIncludeParents || !Cast<UBlueprintGeneratedClass>(Current))
			{
				break;
			}
		}
		return Chain;
	}

	void NiagaraScriptsOf(UNiagaraSystem* System, TArray<UNiagaraScript*>& Out)
	{
		Out.Add(System->GetSystemSpawnScript());
		Out.Add(System->GetSystemUpdateScript());
		for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
		{
			if (FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData())
			{
				Data->GetScripts(Out, false);
			}
		}
		Out.Remove(nullptr);
	}

	bool IsWholeNumberType(const FString& Type)
	{
		return Type == TEXT("int32") || Type == TEXT("NiagaraInt32") || Type == TEXT("bool") || Type == TEXT("NiagaraBool");
	}
}

// ---- Text --------------------------------------------------------------------------------------------------------

FString UOverlayKitEditorLibrary::ExportObjectText(UObject* Object)
{
	if (!Object)
	{
		return FString();
	}
	FStringOutputDevice Out;
	UExporter::ExportToOutputDevice(nullptr, Object, nullptr, Out, TEXT("copy"), 0, PPF_Copy | PPF_ExportsNotFullyQualified, false);
	return MoveTemp(Out);
}

FString UOverlayKitEditorLibrary::ExportPropertyText(UObject* Object, FName PropertyName)
{
	FString Text;
	if (Object)
	{
		if (const FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), PropertyName))
		{
			Property->ExportTextItem_InContainer(Text, Object, nullptr, Object, PPF_None);
		}
	}
	return Text;
}

bool UOverlayKitEditorLibrary::ImportPropertyText(UObject* Object, FName PropertyName, const FString& Text)
{
	if (!Object)
	{
		return false;
	}
	FProperty* Property = FindFProperty<FProperty>(Object->GetClass(), PropertyName);
	if (!Property)
	{
		return false;
	}
	Object->Modify();
	const TCHAR* Result = Property->ImportText_InContainer(*Text, Object, Object, PPF_None);
	FPropertyChangedEvent Event(Property);
	Object->PostEditChangeProperty(Event);
	Object->MarkPackageDirty();
	return Result != nullptr;
}

// ---- Blueprints --------------------------------------------------------------------------------------------------

TArray<FString> UOverlayKitEditorLibrary::DescribeClassProperties(UClass* Class, bool bIncludeBlueprintParents)
{
	TArray<FString> Lines;
	for (UClass* Current : BlueprintChain(Class, bIncludeBlueprintParents))
	{
		for (TFieldIterator<FProperty> It(Current, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			Lines.Add(FString::Printf(TEXT("[%s] %s : %s"), *Current->GetName(), *It->GetName(), *It->GetCPPType()));
		}
	}
	return Lines;
}

TArray<FString> UOverlayKitEditorLibrary::DescribeClassFunctions(UClass* Class, bool bIncludeBlueprintParents)
{
	TArray<FString> Lines;
	for (UClass* Current : BlueprintChain(Class, bIncludeBlueprintParents))
	{
		for (TFieldIterator<UFunction> It(Current, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			TArray<FString> Params;
			for (TFieldIterator<FProperty> ParamIt(*It); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
			{
				const bool bOut = ParamIt->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm);
				Params.Add(FString::Printf(TEXT("%s%s %s"), bOut ? TEXT("out ") : TEXT(""), *ParamIt->GetCPPType(), *ParamIt->GetName()));
			}
			Lines.Add(FString::Printf(TEXT("[%s] %s(%s)"), *Current->GetName(), *It->GetName(), *FString::Join(Params, TEXT(", "))));
		}
	}
	return Lines;
}

TArray<FString> UOverlayKitEditorLibrary::DescribeClassComponents(UClass* ActorClass)
{
	TArray<FString> Lines;
	if (!ActorClass || !ActorClass->IsChildOf(AActor::StaticClass()))
	{
		return Lines;
	}
	const AActor* CDO = ActorClass->GetDefaultObject<AActor>();
	TInlineComponentArray<UActorComponent*> Native(CDO);
	for (const UActorComponent* Component : Native)
	{
		const USceneComponent* Scene = Cast<USceneComponent>(Component);
		Lines.Add(FString::Printf(TEXT("[native] %s : %s (%s)"), *Component->GetName(), *Component->GetClass()->GetName(),
			Scene && Scene->GetAttachParent() ? *Scene->GetAttachParent()->GetName() : TEXT("-")));
	}
	for (UClass* Current = ActorClass; Current; Current = Current->GetSuperClass())
	{
		const UBlueprintGeneratedClass* Generated = Cast<UBlueprintGeneratedClass>(Current);
		if (!Generated || !Generated->SimpleConstructionScript)
		{
			continue;
		}
		for (const USCS_Node* Node : Generated->SimpleConstructionScript->GetAllNodes())
		{
			if (Node && Node->ComponentTemplate)
			{
				Lines.Add(FString::Printf(TEXT("[%s] %s : %s (%s, socket %s)"), *Current->GetName(), *Node->GetVariableName().ToString(),
					*Node->ComponentTemplate->GetClass()->GetName(), *Node->ParentComponentOrVariableName.ToString(), *Node->AttachToName.ToString()));
			}
		}
	}
	return Lines;
}

UActorComponent* UOverlayKitEditorLibrary::AddBlueprintComponent(UBlueprint* Blueprint, TSubclassOf<UActorComponent> ComponentClass, FName ComponentName)
{
	if (!Blueprint || !ComponentClass || !Blueprint->SimpleConstructionScript)
	{
		return nullptr;
	}
	if (const USCS_Node* Existing = Blueprint->SimpleConstructionScript->FindSCSNode(ComponentName))
	{
		return Existing->ComponentTemplate;
	}
	USCS_Node* Node = Blueprint->SimpleConstructionScript->CreateNode(ComponentClass, ComponentName);
	if (!Node)
	{
		return nullptr;
	}
	Blueprint->SimpleConstructionScript->AddNode(Node);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	// Compiling can re-instance templates: look the node up again rather than trusting the old pointer.
	const USCS_Node* Fresh = Blueprint->SimpleConstructionScript->FindSCSNode(ComponentName);
	return Fresh ? Fresh->ComponentTemplate : nullptr;
}

bool UOverlayKitEditorLibrary::AddBlueprintBoolVariable(UBlueprint* Blueprint, FName VariableName)
{
	if (!Blueprint)
	{
		return false;
	}
	if (FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, VariableName) != INDEX_NONE)
	{
		return true;
	}
	FEdGraphPinType Type;
	Type.PinCategory = TEXT("bool");
	if (!FBlueprintEditorUtils::AddMemberVariable(Blueprint, VariableName, Type))
	{
		return false;
	}
	return CompileBlueprint(Blueprint);
}

bool UOverlayKitEditorLibrary::CompileBlueprint(UBlueprint* Blueprint)
{
	if (!Blueprint)
	{
		return false;
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	return Blueprint->Status == BS_UpToDate || Blueprint->Status == BS_UpToDateWithWarnings;
}

FTransform UOverlayKitEditorLibrary::EnsureSkeletonSocket(USkeletalMesh* Mesh, FName SocketName, FName BoneName, const FTransform& Seed, bool& bCreated)
{
	bCreated = false;
	USkeleton* Skeleton = Mesh ? Mesh->GetSkeleton() : nullptr;
	if (!Skeleton)
	{
		return Seed;
	}
	USkeletalMeshSocket* Socket = Skeleton->FindSocket(SocketName);
	if (!Socket)
	{
		Skeleton->Modify();
		Socket = NewObject<USkeletalMeshSocket>(Skeleton, NAME_None, RF_Transactional);
		Socket->SocketName = SocketName;
		Socket->BoneName = BoneName;
		Socket->RelativeLocation = Seed.GetLocation();
		Socket->RelativeRotation = Seed.Rotator();
		Socket->RelativeScale = Seed.GetScale3D();
		Skeleton->Sockets.Add(Socket);
		Skeleton->MarkPackageDirty();
		bCreated = true;
	}
	return FTransform(Socket->RelativeRotation, Socket->RelativeLocation, Socket->RelativeScale);
}

// ---- Niagara -----------------------------------------------------------------------------------------------------

TArray<FString> UOverlayKitEditorLibrary::DescribeNiagaraParameters(UNiagaraSystem* System)
{
	TArray<FString> Lines;
	if (!System)
	{
		return Lines;
	}
	TArray<UNiagaraScript*> Scripts;
	NiagaraScriptsOf(System, Scripts);
	for (UNiagaraScript* Script : Scripts)
	{
		const FNiagaraParameterStore& Store = Script->RapidIterationParameters;
		for (const FNiagaraVariableWithOffset& Var : Store.ReadParameterVariables())
		{
			const int32 Size = Var.GetSizeInBytes();
			const uint8* Data = Store.GetParameterData(Var);
			const FString Type = Var.GetType().GetName();
			FString Numbers;
			if (Data && IsWholeNumberType(Type))
			{
				Numbers = FString::FromInt(*reinterpret_cast<const int32*>(Data));
			}
			else if (Data && Size % 4 == 0 && Size <= 16)
			{
				for (int32 Index = 0; Index < Size / 4; ++Index)
				{
					Numbers += FString::Printf(TEXT("%s%.3f"), Index ? TEXT(" ") : TEXT(""), reinterpret_cast<const float*>(Data)[Index]);
				}
			}
			else
			{
				Numbers = FString::Printf(TEXT("(%d bytes)"), Size);
			}
			Lines.Add(FString::Printf(TEXT("%s | %s | %s | %s"), *Script->GetName(), *Var.GetName().ToString(), *Type, *Numbers));
		}
	}
	return Lines;
}

int32 UOverlayKitEditorLibrary::SetNiagaraParameter(UNiagaraSystem* System, const FString& NameEnd, const TArray<float>& Values)
{
	int32 Set = 0;
	if (!System || Values.Num() == 0)
	{
		return 0;
	}
	TArray<UNiagaraScript*> Scripts;
	NiagaraScriptsOf(System, Scripts);
	for (UNiagaraScript* Script : Scripts)
	{
		FNiagaraParameterStore& Store = Script->RapidIterationParameters;
		TArray<FNiagaraVariableWithOffset> Vars(Store.ReadParameterVariables());
		for (const FNiagaraVariableWithOffset& Var : Vars)
		{
			if (!Var.GetName().ToString().EndsWith(NameEnd))
			{
				continue;
			}
			const int32 Size = Var.GetSizeInBytes();
			uint8 Buffer[16] = {};
			if (IsWholeNumberType(Var.GetType().GetName()))
			{
				const int32 Whole = FMath::RoundToInt(Values[0]);
				FMemory::Memcpy(Buffer, &Whole, 4);
			}
			else if (Size % 4 == 0 && Size <= 16 && Values.Num() >= Size / 4)
			{
				FMemory::Memcpy(Buffer, Values.GetData(), Size);
			}
			else
			{
				continue;
			}
			Script->Modify();
			if (Store.SetParameterData(Buffer, FNiagaraVariable(Var), false))
			{
				++Set;
			}
		}
	}
	if (Set > 0)
	{
		System->MarkPackageDirty();
	}
	return Set;
}

int32 UOverlayKitEditorLibrary::SetNiagaraLocalSpace(UNiagaraSystem* System, bool bLocal)
{
	int32 Changed = 0;
	if (!System)
	{
		return 0;
	}
	for (const FNiagaraEmitterHandle& Handle : System->GetEmitterHandles())
	{
		if (FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData())
		{
			if (Data->bLocalSpace != bLocal)
			{
				if (UNiagaraEmitter* Emitter = Handle.GetInstance().Emitter)
				{
					Emitter->Modify();
				}
				Data->bLocalSpace = bLocal;
				++Changed;
			}
		}
	}
	if (Changed > 0)
	{
		System->MarkPackageDirty();
	}
	return Changed;
}

bool UOverlayKitEditorLibrary::CompileNiagaraSystem(UNiagaraSystem* System)
{
	if (!System)
	{
		return false;
	}
	System->RequestCompile(true);
	System->WaitForCompilationComplete(false, false);
	return true;
}

// ---- Animation ---------------------------------------------------------------------------------------------------

UBlendSpace* UOverlayKitEditorLibrary::BuildSpeedBlendSpace(const FString& PackagePath, USkeleton* Skeleton, const TArray<UAnimSequence*>& Clips, const TArray<float>& Speeds)
{
	if (!Skeleton || Clips.Num() == 0 || Clips.Num() != Speeds.Num())
	{
		return nullptr;
	}
	const FString Name = FPackageName::GetLongPackageAssetName(PackagePath);
	UBlendSpace1D* Space = LoadObject<UBlendSpace1D>(nullptr, *(PackagePath + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	const bool bNew = Space == nullptr;
	if (!Space)
	{
		UPackage* Package = CreatePackage(*PackagePath);
		Space = NewObject<UBlendSpace1D>(Package, *Name, RF_Public | RF_Standalone | RF_Transactional);
	}
	Space->Modify();
	while (Space->GetNumberOfBlendSamples() > 0)
	{
		Space->DeleteSample(0);
	}
	Space->SetSkeleton(Skeleton);
	float Top = 1.f;
	for (const float Speed : Speeds)
	{
		Top = FMath::Max(Top, Speed);
	}
	// BlendParameters is protected; reach it through reflection, as the editor's details panel does.
	if (const FStructProperty* Parameters = FindFProperty<FStructProperty>(UBlendSpace::StaticClass(), TEXT("BlendParameters")))
	{
		FBlendParameter* Parameter = Parameters->ContainerPtrToValuePtr<FBlendParameter>(Space, 0);
		Parameter->DisplayName = TEXT("Speed");
		Parameter->Min = 0.f;
		Parameter->Max = Top;
		Parameter->GridNum = 12;
	}
	for (int32 Index = 0; Index < Clips.Num(); ++Index)
	{
		if (Clips[Index])
		{
			Space->AddSample(Clips[Index], FVector(Speeds[Index], 0.f, 0.f));
		}
	}
	Space->ValidateSampleData();
	Space->ResampleData();
	Space->PostEditChange();
	Space->MarkPackageDirty();
	if (bNew)
	{
		FAssetRegistryModule::AssetCreated(Space);
	}
	return Space;
}

TArray<FString> UOverlayKitEditorLibrary::BuildOverlayAnimBlueprint(const FString& PackagePath, USkeleton* Skeleton, UAnimSequence* CarryPose, UAnimSequence* RestPose,
	FName ArmRootBone, bool bRootSpace, const TArray<FName>& GripBones, FName UpperBodySlot, FName UpperBodyRootBone)
{
	TArray<FString> Report;
	auto Fail = [&Report](const FString& Why)
	{
		Report.Insert(TEXT("FAILED ") + Why, 0);
		return Report;
	};
	if (!Skeleton || !CarryPose || !RestPose || ArmRootBone.IsNone())
	{
		return Fail(TEXT("skeleton, carry pose, rest pose and arm root bone are all needed"));
	}

	// The asset: made once with the factory (it brings the AnimGraph and its output node), rebuilt in place after that.
	const FString AssetName = FPackageName::GetLongPackageAssetName(PackagePath);
	const FString Folder = FPackageName::GetLongPackagePath(PackagePath);
	UAnimBlueprint* Blueprint = LoadObject<UAnimBlueprint>(nullptr, *(PackagePath + TEXT(".") + AssetName), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Blueprint)
	{
		IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
		UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>();
		Factory->TargetSkeleton = Skeleton;
		Factory->ParentClass = UOverlayAnimInstance::StaticClass();
		Blueprint = Cast<UAnimBlueprint>(AssetTools.CreateAsset(AssetName, Folder, UAnimBlueprint::StaticClass(), Factory));
		Report.Add(FString::Printf(TEXT("created %s"), *PackagePath));
	}
	if (!Blueprint)
	{
		return Fail(TEXT("could not create the AnimBlueprint"));
	}
	if (!Blueprint->ParentClass || !Blueprint->ParentClass->IsChildOf(UOverlayAnimInstance::StaticClass()))
	{
		// The graph reads members of the parent class: compile with the parent first, or the Get nodes find nothing.
		Blueprint->ParentClass = UOverlayAnimInstance::StaticClass();
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
	}
	UEdGraph* Graph = nullptr;
	for (UEdGraph* Candidate : Blueprint->FunctionGraphs)
	{
		if (Candidate && Candidate->GetFName() == TEXT("AnimGraph"))
		{
			Graph = Candidate;
		}
	}
	if (!Graph)
	{
		return Fail(TEXT("the AnimBlueprint has no AnimGraph"));
	}
	const UEdGraphSchema* Schema = Graph->GetSchema();

	// A rebuild takes out EVERYTHING but the output node. Rebuilt "in place" over an older graph, old nodes that nothing
	// switched off stayed in the chain (a second hip drop that nobody asked for): start clean every time.
	UAnimGraphNode_Root* Root = nullptr;
	TArray<UEdGraphNode*> Old;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		if (UAnimGraphNode_Root* AsRoot = Cast<UAnimGraphNode_Root>(Node))
		{
			Root = AsRoot;
		}
		else
		{
			Old.Add(Node);
		}
	}
	if (!Root)
	{
		return Fail(TEXT("the AnimGraph has no output node"));
	}
	for (UEdGraphNode* Node : Old)
	{
		Node->BreakAllNodeLinks();
		Graph->RemoveNode(Node);
	}
	Root->BreakAllNodeLinks();
	const int32 X = Root->NodePosX - 2200;
	const int32 Y = Root->NodePosY;

	int32 Wanted = 0;
	int32 Made = 0;
	auto Link = [&](UEdGraphPin* From, UEdGraphPin* To, const TCHAR* What)
	{
		++Wanted;
		const bool bOk = From && To && Schema->TryCreateConnection(From, To);
		Made += bOk ? 1 : 0;
		Report.Add(FString::Printf(TEXT("link %s: %s"), What, bOk ? TEXT("ok") : TEXT("FAILED")));
	};
	auto In = [](UEdGraphNode* Node, const TCHAR* Name) { return Node ? Node->FindPin(FName(Name), EGPD_Input) : nullptr; };
	auto Out = [](UEdGraphNode* Node, const TCHAR* Name = TEXT("Pose")) { return Node ? Node->FindPin(FName(Name), EGPD_Output) : nullptr; };

	auto MakeGet = [&](FName Member, int32 PosX, int32 PosY)
	{
		FGraphNodeCreator<UK2Node_VariableGet> Creator(*Graph);
		UK2Node_VariableGet* Node = Creator.CreateNode(false);
		Node->VariableReference.SetSelfMember(Member);
		Node->NodePosX = PosX;
		Node->NodePosY = PosY;
		Creator.Finalize();
		return Node;
	};
	// A pose output takes ONE link: a second TryCreateConnection silently replaces the first, and the node left without
	// a source evaluates the reference pose (arms out like a T). Every clip that is read twice is a new node.
	auto MakeClip = [&](UAnimSequence* Asset, int32 PosX, int32 PosY)
	{
		FGraphNodeCreator<UAnimGraphNode_SequenceEvaluator> Creator(*Graph);
		UAnimGraphNode_SequenceEvaluator* Node = Creator.CreateNode(false);
		Node->NodePosX = PosX;
		Node->NodePosY = PosY;
		Creator.Finalize();
		Node->SetAnimationAsset(Asset);
		return Node;
	};
	auto MakeLayer = [&](const TArray<FName>& Bones, bool bMeshSpace, bool bInRoot, int32 PosX, int32 PosY)
	{
		FGraphNodeCreator<UAnimGraphNode_LayeredBoneBlend> Creator(*Graph);
		UAnimGraphNode_LayeredBoneBlend* Node = Creator.CreateNode(false);
		Node->NodePosX = PosX;
		Node->NodePosY = PosY;
		Creator.Finalize();
		if (Node->Node.LayerSetup.Num() < 1)
		{
			Node->Node.LayerSetup.SetNum(1);
		}
		Node->Node.LayerSetup[0].BranchFilters.Reset();
		for (const FName& Bone : Bones)
		{
			FBranchFilter Filter;
			Filter.BoneName = Bone;
			Filter.BlendDepth = 0;
			Node->Node.LayerSetup[0].BranchFilters.Add(Filter);
		}
		Node->Node.bMeshSpaceRotationBlend = bMeshSpace;
		Node->Node.bRootSpaceRotationBlend = bInRoot;
		// The body's curves pass a held pose untouched: by default the blended layer's curves are written over the
		// base's, and a curve the overlay reads (overlay_off) comes out wrong.
		Node->Node.CurveBlendOption = ECurveBlendOption::UseBasePose;
		Node->ReconstructNode();
		return Node;
	};

	// input pose: GASP's finished pose
	FGraphNodeCreator<UAnimGraphNode_LinkedInputPose> InputCreator(*Graph);
	UAnimGraphNode_LinkedInputPose* Input = InputCreator.CreateNode(false);
	Input->NodePosX = X;
	Input->NodePosY = Y;
	InputCreator.Finalize();

	UEdGraphPin* BodySource = Out(Input);
	if (!UpperBodySlot.IsNone() && !UpperBodyRootBone.IsNone())
	{
		// A slot from the spine up, for clips that play over locomotion (a swing in a jump, a draw at a walk). With nothing
		// in it the slot hands its source straight on and the layer changes nothing. Its rotations blend in mesh space
		// (bone-local kept a clip's head counter-turn without the hip turn it answers: the head looked sideways) and in
		// the root bone's space (the component's space twisted trunk against legs when GASP's root lagged in a pivot).
		FGraphNodeCreator<UAnimGraphNode_SaveCachedPose> RawCreator(*Graph);
		UAnimGraphNode_SaveCachedPose* Raw = RawCreator.CreateNode(false);
		Raw->NodePosX = X + 250;
		Raw->NodePosY = Y - 300;
		Raw->CacheName = TEXT("Incoming");
		RawCreator.Finalize();
		Link(BodySource, In(Raw, TEXT("Pose")), TEXT("input -> incoming cache"));
		auto UseRaw = [&](int32 PosY)
		{
			FGraphNodeCreator<UAnimGraphNode_UseCachedPose> Creator(*Graph);
			UAnimGraphNode_UseCachedPose* Node = Creator.CreateNode(false);
			Node->NodePosX = X + 500;
			Node->NodePosY = PosY;
			Node->SaveCachedPoseNode = Raw;
			if (const FStrProperty* NameProperty = FindFProperty<FStrProperty>(UAnimGraphNode_UseCachedPose::StaticClass(), TEXT("NameOfCache")))
			{
				NameProperty->SetPropertyValue_InContainer(Node, Raw->CacheName);
			}
			Creator.Finalize();
			return Node;
		};
		FGraphNodeCreator<UAnimGraphNode_Slot> SlotCreator(*Graph);
		UAnimGraphNode_Slot* Slot = SlotCreator.CreateNode(false);
		Slot->NodePosX = X + 750;
		Slot->NodePosY = Y - 500;
		Slot->Node.SlotName = UpperBodySlot;
		SlotCreator.Finalize();
		Slot->ReconstructNode();
		Link(Out(UseRaw(Y - 500)), In(Slot, TEXT("Source")), TEXT("incoming -> upper-body slot"));
		UAnimGraphNode_LayeredBoneBlend* Upper = MakeLayer({ UpperBodyRootBone }, true, true, X + 1000, Y - 400);
		// (curves of a clip in the slot must come through even while the layer's weight is low)
		Upper->Node.CurveBlendOption = ECurveBlendOption::UseMaxValue;
		Link(Out(UseRaw(Y - 300)), In(Upper, TEXT("BasePose")), TEXT("incoming -> upper layer base"));
		Link(Out(Slot), In(Upper, TEXT("BlendPoses_0")), TEXT("slot -> upper layer"));
		BodySource = Out(Upper);
		Report.Add(FString::Printf(TEXT("upper-body slot %s from %s"), *UpperBodySlot.ToString(), *UpperBodyRootBone.ToString()));
	}

	FGraphNodeCreator<UAnimGraphNode_SaveCachedPose> SaveCreator(*Graph);
	UAnimGraphNode_SaveCachedPose* Save = SaveCreator.CreateNode(false);
	Save->NodePosX = X + 1300;
	Save->NodePosY = Y;
	Save->CacheName = TEXT("Body");
	SaveCreator.Finalize();
	Link(BodySource, In(Save, TEXT("Pose")), TEXT("body -> cache"));
	auto UseBody = [&](int32 PosX, int32 PosY)
	{
		FGraphNodeCreator<UAnimGraphNode_UseCachedPose> Creator(*Graph);
		UAnimGraphNode_UseCachedPose* Node = Creator.CreateNode(false);
		Node->NodePosX = PosX;
		Node->NodePosY = PosY;
		Node->SaveCachedPoseNode = Save;
		// NameOfCache is private; it is what the node falls back on to find its cache after a reload.
		if (const FStrProperty* NameProperty = FindFProperty<FStrProperty>(UAnimGraphNode_UseCachedPose::StaticClass(), TEXT("NameOfCache")))
		{
			NameProperty->SetPropertyValue_InContainer(Node, Save->CacheName);
		}
		Creator.Finalize();
		return Node;
	};

	// carried = CarryPose + ArmShare * (Body - RestPose): the held pose with the body's own motion added back, bone-local.
	// Never a mesh-space difference from GASP's pose: its root lags the capsule by up to half a turn in a pivot, and
	// that turn would then be in every bone.
	FGraphNodeCreator<UAnimGraphNode_MakeDynamicAdditive> MotionCreator(*Graph);
	UAnimGraphNode_MakeDynamicAdditive* Motion = MotionCreator.CreateNode(false);
	Motion->NodePosX = X + 1900;
	Motion->NodePosY = Y + 500;
	Motion->Node.bMeshSpaceAdditive = false;
	MotionCreator.Finalize();
	Link(Out(MakeClip(RestPose, X + 1600, Y + 400)), In(Motion, TEXT("Base")), TEXT("rest pose -> motion base"));
	Link(Out(UseBody(X + 1600, Y + 600)), In(Motion, TEXT("Additive")), TEXT("body -> motion"));

	FGraphNodeCreator<UAnimGraphNode_ApplyAdditive> SwingCreator(*Graph);
	UAnimGraphNode_ApplyAdditive* Swing = SwingCreator.CreateNode(false);
	Swing->NodePosX = X + 2200;
	Swing->NodePosY = Y + 300;
	Swing->Node.AlphaInputType = EAnimAlphaInputType::Float;
	SwingCreator.Finalize();
	Link(Out(MakeClip(CarryPose, X + 1900, Y + 250)), In(Swing, TEXT("Base")), TEXT("carry pose -> swing base"));
	Link(Out(Motion), In(Swing, TEXT("Additive")), TEXT("motion -> swing"));
	Link(MakeGet(GET_MEMBER_NAME_CHECKED(UOverlayAnimInstance, ArmShare), X + 1900, Y + 700)->GetValuePin(), In(Swing, TEXT("Alpha")), TEXT("ArmShare -> swing alpha"));

	// arm = the carried pose from ArmRootBone down, the body everywhere else
	UAnimGraphNode_LayeredBoneBlend* Arm = MakeLayer({ ArmRootBone }, bRootSpace, bRootSpace, X + 2500, Y);
	Link(Out(UseBody(X + 2200, Y - 100)), In(Arm, TEXT("BasePose")), TEXT("body -> arm layer base"));
	Link(Out(Swing), In(Arm, TEXT("BlendPoses_0")), TEXT("carried -> arm layer"));

	// switch: the carry, or the body's own pose under a clip that brings its own arms (CarryOff, eased in C++)
	FGraphNodeCreator<UAnimGraphNode_TwoWayBlend> SwitchCreator(*Graph);
	UAnimGraphNode_TwoWayBlend* Switch = SwitchCreator.CreateNode(false);
	Switch->NodePosX = X + 2800;
	Switch->NodePosY = Y;
	SwitchCreator.Finalize();
	Switch->ReconstructNode();
	Link(Out(Arm), In(Switch, TEXT("A")), TEXT("arm layer -> switch A"));
	Link(Out(UseBody(X + 2500, Y + 250)), In(Switch, TEXT("B")), TEXT("body -> switch B"));
	Link(MakeGet(GET_MEMBER_NAME_CHECKED(UOverlayAnimInstance, CarryOff), X + 2500, Y + 400)->GetValuePin(), In(Switch, TEXT("Alpha")), TEXT("CarryOff -> switch alpha"));
	UEdGraphPin* Result = Out(Switch);

	// fingers: replaced, always (an additive pose does not close a hand round a handle)
	if (GripBones.Num() > 0)
	{
		UAnimGraphNode_LayeredBoneBlend* Grip = MakeLayer(GripBones, false, false, X + 3100, Y);
		Link(Result, In(Grip, TEXT("BasePose")), TEXT("switch -> fingers base"));
		Link(Out(MakeClip(CarryPose, X + 2800, Y + 300)), In(Grip, TEXT("BlendPoses_0")), TEXT("carry pose -> fingers"));
		Link(MakeGet(GET_MEMBER_NAME_CHECKED(UOverlayAnimInstance, GripAlpha), X + 2800, Y + 450)->GetValuePin(), In(Grip, TEXT("BlendWeights_0")), TEXT("GripAlpha -> fingers weight"));
		Result = Out(Grip);
	}
	Link(Result, In(Root, TEXT("Result")), TEXT("-> output"));

	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	FKismetEditorUtilities::CompileBlueprint(Blueprint);
	const bool bCompiled = Blueprint->Status == BS_UpToDate || Blueprint->Status == BS_UpToDateWithWarnings;
	Report.Insert(FString::Printf(TEXT("%s %s: %d of %d links, %s"), (bCompiled && Made == Wanted) ? TEXT("OK") : TEXT("FAILED"), *PackagePath, Made, Wanted,
		bCompiled ? TEXT("compiled") : TEXT("DID NOT COMPILE")), 0);
	return Report;
}
