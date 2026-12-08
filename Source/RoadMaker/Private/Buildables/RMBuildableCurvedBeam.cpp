#include "Buildables/RMBuildableCurvedBeam.h"
#include "RoadMakerModule.h"
#include "FGBuildableBeam.h"
#include "InstanceData.h"
#include "ProceduralMeshComponent.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"

ARMBuildableCurvedBeam::ARMBuildableCurvedBeam(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	mLODDistance = 0.f; // the game's mesh has its own detail levels
}

void ARMBuildableCurvedBeam::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARMBuildableCurvedBeam, mEnd);
	DOREPLIFETIME(ARMBuildableCurvedBeam, mControl);
	DOREPLIFETIME(ARMBuildableCurvedBeam, mEndUp);
}

void ARMBuildableCurvedBeam::SetShape(const FVector& End, const FVector& Control, const FVector& EndUp)
{
	mEnd = End;
	mControl = Control;
	mEndUp = EndUp.GetSafeNormal();
	if (HasActorBegunPlay())
	{
		RebuildMesh();
	}
}

void ARMBuildableCurvedBeam::GetBlueprintPreviewParts(TArray<UStaticMeshComponent*>& Out) const
{
	for (USplineMeshComponent* Part : mParts)
	{
		if (Part)
		{
			Out.Add(Part);
		}
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// The curve
// ---------------------------------------------------------------------------------------------------------------------

namespace
{
	FVector Bezier(const FVector& C, const FVector& B, float U)
	{
		// Start at the origin: (1-u)^2 * 0 + 2(1-u)u C + u^2 B.
		return 2.f * (1.f - U) * U * C + U * U * B;
	}

	FVector BezierDerivative(const FVector& C, const FVector& B, float U)
	{
		return 2.f * (1.f - U) * C + 2.f * U * (B - C);
	}

	/** Signed angle (radians) turning From onto To around Axis (right hand), both square to Axis. */
	float SignedAngle(const FVector& From, const FVector& To, const FVector& Axis)
	{
		return FMath::Atan2(FVector::DotProduct(FVector::CrossProduct(From, To), Axis), FVector::DotProduct(From, To));
	}

	/** V made square to Axis (unit); Fallback if V runs along Axis. */
	FVector SquareTo(const FVector& V, const FVector& Axis, const FVector& Fallback)
	{
		const FVector P = V - Axis * FVector::DotProduct(V, Axis);
		return P.SizeSquared() > 1e-6f ? P.GetSafeNormal() : Fallback;
	}

	/** Spline mesh slice axes (mesh axis indices) for each forward axis: X -> (Y, Z), Y -> (Z, X), Z -> (X, Y). */
	constexpr int32 SliceRight[3] = { 1, 2, 0 };
	constexpr int32 SliceUp[3] = { 2, 0, 1 };

	/** Longest spline piece (cm): longer tiles are squeezed a little so curves stay round. */
	constexpr float MaxPieceLength = 200.f;
}

FVector ARMBuildableCurvedBeam::ControlPoint(const FVector& End, const FVector& EndDir)
{
	const float D = End.Size();
	const FVector U = FVector::ForwardVector;          // out of the base
	const FVector V = -EndDir.GetSafeNormal();         // out of the end's surface
	const FVector Fallback = (U * (0.5f * D) + End + V * (0.5f * D)) * 0.5f;
	if (D < 1.f)
	{
		return Fallback;
	}
	// Closest points of the lines t * U and End + s * V.
	const FVector W0 = -End;
	const float B = FVector::DotProduct(U, V);
	const float Dd = FVector::DotProduct(U, W0);
	const float E = FVector::DotProduct(V, W0);
	const float Den = 1.f - B * B;
	if (Den < 0.05f)
	{
		return Fallback; // (nearly) parallel lines: straight on, or an arch between two faces looking the same way
	}
	const float T = (B * E - Dd) / Den;
	const float S = (E - B * Dd) / Den;
	if (T < 0.1f * D || S < 0.1f * D || T > 2.f * D || S > 2.f * D)
	{
		return Fallback; // the lines meet behind one of the ends, or very far out
	}
	const FVector P = U * T;
	const FVector Q = End + V * S;
	if (FVector::Dist(P, Q) > 0.5f * D)
	{
		return Fallback; // they pass far from each other
	}
	return (P + Q) * 0.5f;
}

float ARMBuildableCurvedBeam::CurveLength(const FVector& End, const FVector& Control)
{
	float Length = 0.f;
	FVector Prev = FVector::ZeroVector;
	constexpr int32 N = 64;
	for (int32 I = 1; I <= N; ++I)
	{
		const FVector P = Bezier(Control, End, static_cast<float>(I) / N);
		Length += FVector::Dist(Prev, P);
		Prev = P;
	}
	return Length;
}

void ARMBuildableCurvedBeam::SampleFrames(const FVector& End, const FVector& Control, const FVector& EndUp, TArray<FRMFrame>& Out, float Step)
{
	const float Length = CurveLength(End, Control);
	const int32 N = FMath::Clamp(FMath::CeilToInt(Length / FMath::Max(Step, 1.f)), 8, 512);
	Out.Reset(N + 1);
	// Up carried along the curve without turning about it (each step: the last up made square to the new direction).
	FVector Up = FVector::UpVector;
	for (int32 I = 0; I <= N; ++I)
	{
		const float U = static_cast<float>(I) / N;
		FRMFrame F;
		F.Pos = Bezier(Control, End, U);
		F.Fwd = BezierDerivative(Control, End, U).GetSafeNormal();
		if (F.Fwd.IsNearlyZero())
		{
			F.Fwd = I > 0 ? Out.Last().Fwd : FVector::ForwardVector;
		}
		Up = SquareTo(Up, F.Fwd, I > 0 ? Out.Last().Up : FVector::UpVector);
		F.Up = Up;
		F.Dist = I > 0 ? Out.Last().Dist + FVector::Dist(Out.Last().Pos, F.Pos) : 0.f;
		Out.Add(F);
	}
	// The twist: what is left between the carried up and the end's up, the shortest way round (at most half a turn
	// either way: scrolling through whole turns adds nothing), spread evenly along the length.
	const FRMFrame& Last = Out.Last();
	const FVector WantUp = SquareTo(EndUp, Last.Fwd, Last.Up);
	const float Twist = SignedAngle(Last.Up, WantUp, Last.Fwd);
	const float Total = FMath::Max(Last.Dist, 1.f);
	for (FRMFrame& F : Out)
	{
		F.Up = F.Up.RotateAngleAxisRad(Twist * F.Dist / Total, F.Fwd).GetSafeNormal();
		F.Right = FVector::CrossProduct(F.Up, F.Fwd).GetSafeNormal();
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// The game's beam mesh
// ---------------------------------------------------------------------------------------------------------------------

const FRMGameBeamMesh& ARMBuildableCurvedBeam::GetGameBeamMesh(TSubclassOf<AFGBuildable> BeamClass)
{
	static TMap<UClass*, FRMGameBeamMesh> Cache;
	if (const FRMGameBeamMesh* Found = Cache.Find(BeamClass.Get()))
	{
		return *Found;
	}
	FRMGameBeamMesh& Out = Cache.Add(BeamClass.Get());

	// The game's beams are lightweight buildables: their meshes are in the class's instance data.
	TArray<FInstanceData> Instances;
	FString Source;
	if (AFGBuildable* CDO = BeamClass ? BeamClass->GetDefaultObject<AFGBuildable>() : nullptr)
	{
		if (UAbstractInstanceDataObject* Data = CDO->GetLightweightInstanceData())
		{
			Instances = Data->GetInstanceData();
			Source = TEXT("instance data");
		}
		if (!Instances.ContainsByPredicate([](const FInstanceData& I) { return I.StaticMesh != nullptr; }))
		{
			if (AFGBuildableBeam* Beam = Cast<AFGBuildableBeam>(CDO))
			{
				Instances = Beam->GetActorLightweightInstanceData_Implementation();
				Source = TEXT("beam instance data");
			}
		}
	}
	const FInstanceData* Inst = Instances.FindByPredicate([](const FInstanceData& I) { return I.StaticMesh != nullptr; });
	FTransform Rel = FTransform::Identity;
	if (Inst)
	{
		Out.Mesh = Inst->StaticMesh;
		Rel = Inst->RelativeTransform;
		for (UMaterialInterface* M : Inst->OverridenMaterials)
		{
			Out.Materials.Add(M);
		}
	}
	else
	{
		// Fallback: the game's H-beam the Sign Gantry uses (runs along its Z).
		Out.Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FactoryGame/Buildable/Building/Pillars/Mesh/SM_Beam_04.SM_Beam_04"));
		Rel = FTransform(FRotator(0.f, 90.f, -90.f));
		Source = TEXT("fallback H-beam");
	}
	if (!Out.Mesh)
	{
		UE_LOG(LogRoadMaker, Warning, TEXT("Curved beam: no game beam mesh found for %s"), *GetNameSafe(BeamClass.Get()));
		return Out;
	}
	Out.Mesh->AddToRoot(); // kept for good (shared by every curved beam)

	// Which mesh axis runs along the beam (the game beam runs along its actor's X), and where its up is.
	const FQuat ToMesh = Rel.GetRotation().Inverse();
	const FVector AlongMesh = ToMesh.RotateVector(FVector::ForwardVector);
	const FVector UpMesh = ToMesh.RotateVector(FVector::UpVector);
	const FVector AbsAlong = AlongMesh.GetAbs();
	Out.ForwardAxis = AbsAlong.X >= AbsAlong.Y && AbsAlong.X >= AbsAlong.Z ? 0 : (AbsAlong.Y >= AbsAlong.Z ? 1 : 2);
	const int32 R = SliceRight[Out.ForwardAxis];
	const int32 Up = SliceUp[Out.ForwardAxis];
	// Roll turning the slice's up onto the mesh's up (see PlaceParts).
	Out.RollOffset = -FMath::Atan2(UpMesh[R], UpMesh[Up]);

	const FBox Box = Out.Mesh->GetBoundingBox();
	const FVector Scale = Rel.GetScale3D().GetAbs();
	const FVector Size = Box.GetSize();
	const FVector Center = Box.GetCenter();
	Out.TileLength = FMath::Max(Size[Out.ForwardAxis], 10.f);
	FVector2D Half(Size[R] * Scale[R] * 0.5f, Size[Up] * Scale[Up] * 0.5f);
	if (FMath::Abs(FMath::Sin(Out.RollOffset)) > 0.7f)
	{
		Half = FVector2D(Half.Y, Half.X); // turned a quarter: the mesh's width is the beam's height
	}
	Out.HalfSection = Half;
	Out.SectionOffset = FVector2D(-Center[R] * Scale[R], -Center[Up] * Scale[Up]);

	UE_LOG(LogRoadMaker, Log, TEXT("Curved beam: %s from %s (%s): bounds %s, forward axis %d, tile %.0f cm, section %.0f x %.0f cm, roll offset %.0f deg, offset %s, %d vertices, %d override materials"),
		*Out.Mesh->GetPathName(), *GetNameSafe(BeamClass.Get()), *Source, *Box.ToString(), Out.ForwardAxis, Out.TileLength,
		Half.X * 2.f, Half.Y * 2.f, FMath::RadiansToDegrees(Out.RollOffset), *Out.SectionOffset.ToString(),
		Out.Mesh->GetNumVertices(0), Out.Materials.Num());
	return Out;
}

// ---------------------------------------------------------------------------------------------------------------------
// Parts and collision
// ---------------------------------------------------------------------------------------------------------------------

void ARMBuildableCurvedBeam::PlaceParts(AActor* Owner, USceneComponent* Parent, const FRMGameBeamMesh& Beam, const TArray<FRMFrame>& Frames,
	TArray<TObjectPtr<USplineMeshComponent>>& Parts)
{
	if (!Beam.IsValid() || Frames.Num() < 2)
	{
		for (USplineMeshComponent* Part : Parts)
		{
			if (Part)
			{
				Part->DestroyComponent();
			}
		}
		Parts.Reset();
		return;
	}
	// One piece per tile of the mesh (squeezed a little to fit the length; at most MaxPieceLength).
	const float Length = Frames.Last().Dist;
	const float Piece = FMath::Min(Beam.TileLength, MaxPieceLength);
	const int32 Count = FMath::Clamp(FMath::RoundToInt(Length / Piece), 1, 256);
	while (Parts.Num() > Count)
	{
		if (USplineMeshComponent* Part = Parts.Pop())
		{
			Part->DestroyComponent();
		}
	}
	while (Parts.Num() < Count)
	{
		USplineMeshComponent* Part = NewObject<USplineMeshComponent>(Owner);
		Part->SetupAttachment(Parent);
		Part->SetMobility(Parent ? Parent->Mobility.GetValue() : EComponentMobility::Movable);
		Part->SetStaticMesh(Beam.Mesh);
		for (int32 I = 0; I < Beam.Materials.Num(); ++I)
		{
			if (Beam.Materials[I])
			{
				Part->SetMaterial(I, Beam.Materials[I]);
			}
		}
		Part->SetForwardAxis(static_cast<ESplineMeshAxis::Type>(Beam.ForwardAxis), false);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->RegisterComponent();
		Parts.Add(Part);
	}

	// Frame at a distance along the beam (between samples).
	auto FrameAt = [&Frames](float Dist, FVector& OutPos, FVector& OutFwd, FVector& OutUp)
	{
		int32 I = 0;
		while (I < Frames.Num() - 2 && Frames[I + 1].Dist < Dist)
		{
			++I;
		}
		const FRMFrame& A = Frames[I];
		const FRMFrame& B = Frames[I + 1];
		const float T = FMath::Clamp((Dist - A.Dist) / FMath::Max(B.Dist - A.Dist, 0.01f), 0.f, 1.f);
		OutPos = FMath::Lerp(A.Pos, B.Pos, T);
		OutFwd = FMath::Lerp(A.Fwd, B.Fwd, T).GetSafeNormal();
		OutUp = SquareTo(FMath::Lerp(A.Up, B.Up, T), OutFwd, A.Up);
	};

	// The spline mesh's own frame at a slice: its up is SplineUpDir made square to the direction, turned by the roll
	// (the roll turns it the other way round from the right hand rule about the direction), and the mesh's slice-up axis
	// lands on it; RollOffset turns the mesh's own up onto that.
	const float Step = Length / Count;
	for (int32 I = 0; I < Count; ++I)
	{
		FVector P0, F0, U0, P1, F1, U1;
		FrameAt(Step * I, P0, F0, U0);
		FrameAt(Step * (I + 1), P1, F1, U1);
		USplineMeshComponent* Part = Parts[I];
		const FVector Base1 = SquareTo(U0, F1, U1);
		const float Roll1 = SignedAngle(Base1, U1, F1);
		Part->SetSplineUpDir(U0, false);
		Part->SetStartAndEnd(P0, F0 * Step, P1, F1 * Step, false);
		Part->SetStartRoll(Beam.RollOffset, false);
		Part->SetEndRoll(Beam.RollOffset - Roll1, false);
		Part->SetStartOffset(Beam.SectionOffset, false);
		Part->SetEndOffset(Beam.SectionOffset, false);
		Part->UpdateMesh();
	}
}

void ARMBuildableCurvedBeam::BuildBoxes(const TArray<FRMFrame>& Frames, const FVector2D& HalfSection, FRMMesh& Out)
{
	for (int32 I = 0; I + 1 < Frames.Num(); ++I)
	{
		const FRMFrame& A = Frames[I];
		const FRMFrame& B = Frames[I + 1];
		const FVector Fwd = (B.Pos - A.Pos).GetSafeNormal();
		if (Fwd.IsNearlyZero())
		{
			continue;
		}
		const FVector Up = SquareTo(A.Up + B.Up, Fwd, A.Up);
		const FVector Right = FVector::CrossProduct(Up, Fwd);
		const float Half = FVector::Dist(A.Pos, B.Pos) * 0.5f + 1.f;
		Out.AddBox((A.Pos + B.Pos) * 0.5f, Fwd, Right, Up, FVector(Half, HalfSection.X, HalfSection.Y), 100.f);
	}
}

void ARMBuildableCurvedBeam::RebuildMesh()
{
	const FRMGameBeamMesh& Beam = GetGameBeamMesh(mGameBeamClass);
	TArray<FRMFrame> Frames;
	SampleFrames(mEnd, mControl, mEndUp, Frames);

	// Collision only: invisible boxes along the curve.
	mMesh->ClearAllMeshSections();
	ClearFarMesh();
	FRMMesh Boxes;
	BuildBoxes(Frames, Beam.HalfSection, Boxes);
	Boxes.ApplyToSection(mMesh, 0, true);
	ApplyMaterial(0, nullptr);
	const bool bShowBoxes = !Beam.IsValid(); // no game mesh: at least show the shape
	mMesh->SetRenderInMainPass(bShowBoxes);
	mMesh->SetRenderInDepthPass(bShowBoxes);
	mMesh->SetCastShadow(bShowBoxes);

	const int32 Before = mParts.Num();
	PlaceParts(this, GetRootComponent(), Beam, Frames, mParts);
	// The paint was applied (in BeginPlay) before new parts existed: apply it to them now.
	if (mParts.Num() != Before && mParts.Num() > 0 && (HasActorBegunPlay() || IsActorBeginningPlay()))
	{
		ApplyMeshPrimitiveData(mCustomizationData);
	}
}
