#include "Holograms/RMRoadSlopeHologram.h"
#include "Holograms/RMDisqualifiers.h"
#include "Holograms/RMOverlayLines.h"
#include "Buildables/RMBuildableRoad.h"
#include "Buildables/RMBuildableIntersection.h"
#include "RMPerf.h"
#include "RMRoadUtils.h"
#include "RMGeometry.h"
#include "UI/RMScreenHint.h"
#include "ProceduralMeshComponent.h"
#include "Hologram/FGHologramBuildModeDescriptor.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"

ARMRoadSlopeHologram::ARMRoadSlopeHologram()
{
	mOverlayMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SlopeOverlay"));
	if (RootComponent)
	{
		mOverlayMesh->SetupAttachment(RootComponent);
	}
	else
	{
		SetRootComponent(mOverlayMesh);
	}
	mOverlayMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	mOverlayMesh->SetCastShadow(false);
	mCanLockHologram = false;
	mCanNudgeHologram = false;
}

void ARMRoadSlopeHologram::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARMRoadSlopeHologram, mTarget);
	DOREPLIFETIME(ARMRoadSlopeHologram, mTargetX);
	DOREPLIFETIME(ARMRoadSlopeHologram, mSide);
	DOREPLIFETIME(ARMRoadSlopeHologram, mRun);
	DOREPLIFETIME(ARMRoadSlopeHologram, mAll);
	DOREPLIFETIME(ARMRoadSlopeHologram, mKind);
}

void ARMRoadSlopeHologram::BeginPlay()
{
	// Our own default mode, "Normal" with its angle (the game's Default is shared by all buildings).
	if (mBuildModeSlopeNormal)
	{
		mDefaultBuildMode = mBuildModeSlopeNormal;
	}
	Super::BeginPlay();
}

void ARMRoadSlopeHologram::GetSupportedBuildModes_Implementation(TArray<TSubclassOf<UFGBuildGunModeDescriptor>>& out_buildmodes) const
{
	Super::GetSupportedBuildModes_Implementation(out_buildmodes);
	if (mBuildModeSlopeNormal)
	{
		out_buildmodes.AddUnique(TSubclassOf<UFGBuildGunModeDescriptor>(mBuildModeSlopeNormal.Get()));
	}
	if (mBuildModeSlopeSteep)
	{
		out_buildmodes.AddUnique(TSubclassOf<UFGBuildGunModeDescriptor>(mBuildModeSlopeSteep.Get()));
	}
	if (mBuildModeSlopeStraight)
	{
		out_buildmodes.AddUnique(TSubclassOf<UFGBuildGunModeDescriptor>(mBuildModeSlopeStraight.Get()));
	}
	if (mBuildModeSlopeArch)
	{
		out_buildmodes.AddUnique(TSubclassOf<UFGBuildGunModeDescriptor>(mBuildModeSlopeArch.Get()));
	}
	if (mBuildModeSlopeBridge)
	{
		out_buildmodes.AddUnique(TSubclassOf<UFGBuildGunModeDescriptor>(mBuildModeSlopeBridge.Get()));
	}
}

bool ARMRoadSlopeHologram::IsValidHitResult(const FHitResult& InHit) const
{
	const FHitResult hitResult = RMRoadUtils::ThroughMarking(InHit);
	return Cast<ARMBuildableRoad>(hitResult.GetActor()) != nullptr || Cast<ARMBuildableIntersection>(hitResult.GetActor()) != nullptr
		|| Super::IsValidHitResult(hitResult);
}

void ARMRoadSlopeHologram::SetHologramLocationAndRotation(const FHitResult& InHit)
{
	RMPerf::FScope Perf(TEXT("Side Slopes tool, one frame"), InHit.GetActor() ? InHit.GetActor()->GetName() : FString(TEXT("-")));
	const FHitResult hitResult = RMRoadUtils::ThroughMarking(InHit); // aiming at a lane marking = at its road
	ARMBuildableRoad* Hit = Cast<ARMBuildableRoad>(hitResult.GetActor());
	mTarget = Hit && !Hit->GetIsDismantled() && !Hit->IsActorBeingDestroyed() && !Hit->IsHidden() ? Hit : nullptr;
	ARMBuildableIntersection* HitX = Cast<ARMBuildableIntersection>(hitResult.GetActor());
	mTargetX = HitX && !HitX->GetIsDismantled() && !HitX->IsActorBeingDestroyed() && !HitX->IsHidden() ? HitX : nullptr;
	AActor* Target = mTarget ? static_cast<AActor*>(mTarget) : static_cast<AActor*>(mTargetX);
	SetActorLocation(Target ? Target->GetActorLocation() : FVector(hitResult.Location));
	SetActorRotation(FRotator::ZeroRotator);
	// Road: the side aimed at (the hit seen across the road at its nearest point).
	if (mTarget)
	{
		const uint32 FramesKey = HashCombine(GetTypeHash(mTarget), mTarget->SlopeShapeKey());
		if (FramesKey != mTargetFramesKey)
		{
			mTarget->GetWorldFrames(mTargetFrames, 200.f);
			mTargetFramesKey = FramesKey;
		}
		const FRMFrame* Best = nullptr;
		float BestDist = TNumericLimits<float>::Max();
		for (const FRMFrame& F : mTargetFrames)
		{
			const float D = FVector::DistSquared(F.Pos, hitResult.Location);
			if (D < BestDist)
			{
				BestDist = D;
				Best = &F;
			}
		}
		mSide = Best && FVector::DotProduct(FVector(hitResult.Location) - Best->Pos, Best->Right) > 0.f ? 1 : 0;
	}
	else if (mTargetX)
	{
		mRun = FMath::Max(0, mTargetX->RunAt(hitResult.Location)); // the curb nearest the aim
	}
	mAll = mSnapToGuideLines;
	mKind = mBuildModeSlopeBridge && IsCurrentBuildMode(mBuildModeSlopeBridge) ? RMSlopeKind::Bridge
		: mBuildModeSlopeArch && IsCurrentBuildMode(mBuildModeSlopeArch) ? RMSlopeKind::Arch
		: mBuildModeSlopeStraight && IsCurrentBuildMode(mBuildModeSlopeStraight) ? RMSlopeKind::Straight
		: (mBuildModeSlopeSteep && IsCurrentBuildMode(mBuildModeSlopeSteep) ? RMSlopeKind::Steep : RMSlopeKind::Normal);
	if (Target)
	{
		// Measured for the build mode's kind of bank (a steep one reaches the ground in another place).
		const uint32 Key = HashCombine(mTarget ? mTarget->SlopeShapeKey() : mTargetX->SlopeShapeKey(), 3u + mKind);
		if (mMeasuredFor.Get() != Target || mMeasuredKey != Key)
		{
			if (mTarget)
			{
				mTarget->MeasureSlopes(mMeasuredLeft, mMeasuredRight, FRMSlopeKinds::All(3u, mKind));
			}
			else
			{
				mTargetX->MeasureSlopes(mMeasuredLeft, FRMSlopeKinds::All(~0u, mKind));
				mMeasuredRight.Reset();
			}
			mMeasuredFor = Target;
			mMeasuredKey = Key;
		}
	}
	RebuildOverlay();
}

bool ARMRoadSlopeHologram::TargetHasSlopes() const
{
	// The aimed side / curb (with the snap key too: it decides whether all are added or removed).
	return (CurrentMask() & (1u << (mTarget ? mSide : FMath::Min(mRun, 31)))) != 0;
}

uint8 ARMRoadSlopeHologram::TargetKind() const
{
	return CurrentKinds().KindOf(mTarget ? mSide : FMath::Min(mRun, 31));
}

FRMSlopeKinds ARMRoadSlopeHologram::CurrentKinds() const
{
	return mTarget ? mTarget->GetSlopeKinds() : (mTargetX ? mTargetX->GetSlopeKinds() : FRMSlopeKinds());
}

FRMSlopeKinds ARMRoadSlopeHologram::NewKinds() const
{
	// Removed sides / curbs: back to normal; added or changed ones: the build mode's kind.
	const uint32 Requested = RequestedMask();
	FRMSlopeKinds Kinds = CurrentKinds();
	Kinds.Clear(Requested);
	if (!IsRemoving())
	{
		Kinds.Add(FRMSlopeKinds::All(Requested, mKind));
	}
	// An arch bridge is whole or not at all: a road side changed to another kind takes the other side's half arch
	// back to a normal bank (measured again; left off where the ground is too far below).
	if (mTarget && !RMSlopeKind::IsWholeRoad(mKind))
	{
		Kinds.Arch = 0;
		Kinds.Bridge = 0;
	}
	return Kinds;
}

uint32 ARMRoadSlopeHologram::RequestedMask() const
{
	if (mTarget)
	{
		return (mAll || RMSlopeKind::IsWholeRoad(mKind)) ? 3u : (1u << mSide); // an arch bridge: always both sides
	}
	if (mTargetX)
	{
		TArray<int32> Runs;
		int32 NumRuns = 0;
		mTargetX->SampleRuns(Runs, NumRuns);
		const uint32 All = NumRuns >= 32 ? ~0u : ((1u << NumRuns) - 1u);
		return mAll ? All : (1u << FMath::Min(mRun, 31));
	}
	return 0;
}

uint32 ARMRoadSlopeHologram::CurrentMask() const
{
	return mTarget ? mTarget->GetSlopeSides() : (mTargetX ? mTargetX->GetSlopeRuns() : 0u);
}

uint32 ARMRoadSlopeHologram::NewMask() const
{
	return IsRemoving() ? (CurrentMask() & ~RequestedMask()) : (CurrentMask() | RequestedMask());
}

void ARMRoadSlopeHologram::CheckValidPlacement()
{
	// No Super: nothing is placed.
	if (!HasTarget() || (mTargetX && RMSlopeKind::IsWholeRoad(mKind)))
	{
		AddConstructDisqualifier(URMCD_AimAtRoad::StaticClass()); // an arch bridge: roads only
	}
	else if (!IsRemoving())
	{
		// The sides / curbs being added (or changed to the other kind): none may be too deep somewhere (no half banks).
		TArray<FVector2D> L = mMeasuredLeft, R = mMeasuredRight;
		if (mTarget)
		{
			ARMBuildableRoad::MaskSlopeSides(L, R, uint8(RequestedMask()));
		}
		else
		{
			mTargetX->MaskSlopeRuns(L, RequestedMask());
		}
		if (ARMBuildableRoad::SlopeTooDeep(L, R))
		{
			AddConstructDisqualifier(URMCD_SlopeTooDeep::StaticClass());
		}
	}
}

AActor* ARMRoadSlopeHologram::Construct(TArray<AActor*>& out_children, FNetConstructionID constructionID)
{
	// The switch itself (server): measured there, saved with the road and sent to everyone. The road is handed back
	// as "what was built": the build gun reads the returned actor and crashes on none.
	AActor* Built = nullptr;
	ARMBuildableRoad* Road = mTarget;
	ARMBuildableIntersection* Junction = mTargetX;
	if (IsValid(Road) && !Road->GetIsDismantled() && !Road->IsActorBeingDestroyed())
	{
		Road->SetSlopeSides(uint8(NewMask()), NewKinds());
		Built = Road;
	}
	else if (IsValid(Junction) && !Junction->GetIsDismantled() && !Junction->IsActorBeingDestroyed())
	{
		Junction->SetSlopeRuns(NewMask(), NewKinds());
		Built = Junction;
	}
	mTarget = nullptr;
	mTargetX = nullptr;
	mMeasuredFor = nullptr;
	mBanksKey = 0;
	mOverlayKey = 0;
	mOverlayMesh->ClearAllMeshSections();
	return Built;
}

void ARMRoadSlopeHologram::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RMScreenHint::Hide();
	Super::EndPlay(EndPlayReason);
}

void ARMRoadSlopeHologram::RebuildOverlay()
{
	if (!HasTarget())
	{
		mOverlayMesh->ClearAllMeshSections();
		mOverlayKey = 0;
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeAimHint", "Side Slopes: aim at a road, walking path or intersection"));
		return;
	}
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const bool bRemove = IsRemoving();
	const bool bChange = !bRemove && TargetHasSlopes(); // a bank of the other kind: changed to this mode's
	// Only the sides / curbs the click switches (the others' samples flattened). Built again only when the target,
	// its shape or banks, the side / curb or the snap key change (not every frame).
	const uint32 Requested = RequestedMask();
	uint32 BanksKey = HashCombine(GetTypeHash(mTarget ? static_cast<AActor*>(mTarget) : static_cast<AActor*>(mTargetX)), Requested);
	BanksKey = HashCombine(BanksKey, HashCombine(CurrentMask(), HashCombine(mMeasuredKey, bRemove ? 1u : 2u)));
	BanksKey = HashCombine(BanksKey, HashCombine(HashCombine(CurrentKinds().Steep, CurrentKinds().Straight), HashCombine(CurrentKinds().Arch, 5u + mKind)));
	if (BanksKey != mBanksKey)
	{
		mBanksKey = BanksKey;
		mBanksCache = FRMMesh();
		mPreviewLeftCache.Reset();
		mPreviewRightCache.Reset();
		if (mTarget)
		{
			mPreviewLeftCache = bRemove ? mTarget->GetSlopeLeft() : mMeasuredLeft;
			mPreviewRightCache = bRemove ? mTarget->GetSlopeRight() : mMeasuredRight;
			ARMBuildableRoad::MaskSlopeSides(mPreviewLeftCache, mPreviewRightCache, uint8(Requested));
			// The banks only (no caps or floor): the target's own when removing, else the build mode's kind.
			mTarget->BuildSlopeMesh(mPreviewLeftCache, mPreviewRightCache, mBanksCache, true,
				bRemove ? TOptional<FRMSlopeKinds>() : TOptional<FRMSlopeKinds>(FRMSlopeKinds::All(3u, mKind)));
		}
		else
		{
			mPreviewLeftCache = bRemove ? mTargetX->GetSlopeSamples() : mMeasuredLeft;
			mTargetX->MaskSlopeRuns(mPreviewLeftCache, Requested);
			mTargetX->BuildSlopeMesh(mPreviewLeftCache, mBanksCache, true,
				bRemove ? TOptional<FRMSlopeKinds>() : TOptional<FRMSlopeKinds>(FRMSlopeKinds::All(~0u, mKind)));
		}
	}
	const TArray<FVector2D>& PreviewLeft = mPreviewLeftCache;
	const TArray<FVector2D>& PreviewRight = mPreviewRightCache;
	const FRMMesh& Banks = mBanksCache;
	const bool bTooDeep = !bRemove && ARMBuildableRoad::SlopeTooDeep(PreviewLeft, PreviewRight);
	if (mTargetX && RMSlopeKind::IsWholeRoad(mKind))
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeArchRoadsOnly", "Bridges: roads only (aim at a road)"), true);
		mOverlayMesh->ClearAllMeshSections();
		mOverlayKey = 0;
		return;
	}
	if (bRemove && (mAll || RMSlopeKind::IsWholeRoad(mKind)))
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeRemoveHint", "Side Slopes: click to remove the banks"));
	}
	else if (bRemove && mTarget)
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeRemoveSideHint", "Side Slopes: click to remove the bank on this side (red; hold the snap key for both sides)"));
	}
	else if (bRemove)
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeRemoveCurbHint", "Side Slopes: click to remove the bank on this curb (red; hold the snap key for all curbs)"));
	}
	else if (bTooDeep)
	{
		RMScreenHint::Show(GetWorld(), FText::Format(NSLOCTEXT("RoadMaker", "SlopeTooDeepHint", "Side Slopes: the ground is more than {0} m below where the red lines are: no banks here"),
			FText::AsNumber(FMath::RoundToInt(ARMBuildableRoad::SlopeMaxDropFor(mKind) / 100.f))), true);
	}
	else if (bChange)
	{
		RMScreenHint::Show(GetWorld(), mKind == RMSlopeKind::Bridge
			? NSLOCTEXT("RoadMaker", "SlopeToBridgeHint", "Side Slopes: click to make this road an arch bridge on pillars (cyan)")
			: mKind == RMSlopeKind::Arch
			? NSLOCTEXT("RoadMaker", "SlopeToArchHint", "Side Slopes: click to make this road a single arch bridge (cyan)")
			: mKind == RMSlopeKind::Straight
			? NSLOCTEXT("RoadMaker", "SlopeToStraightHint", "Side Slopes: click to make this bank a straight wall (cyan)")
			: (mKind == RMSlopeKind::Steep
				? NSLOCTEXT("RoadMaker", "SlopeToSteepHint", "Side Slopes: click to make this bank steep (cyan)")
				: NSLOCTEXT("RoadMaker", "SlopeToNormalHint", "Side Slopes: click to make this bank normal (cyan)")));
	}
	else if (Banks.IsEmpty())
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeNoneHint", "Side Slopes: no banks needed here (the ground is level with it). Click to turn them on anyway"));
	}
	else if (mKind == RMSlopeKind::Bridge)
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeAddBridgeHint", "Side Slopes: click to build an arch bridge on pillars under this road (cyan)"));
	}
	else if (mKind == RMSlopeKind::Arch)
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeAddArchHint", "Side Slopes: click to build a single arch bridge under this road (cyan)"));
	}
	else if (mAll)
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeAddHint", "Side Slopes: click to add banks down to the ground (cyan)"));
	}
	else if (mTarget)
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeAddSideHint", "Side Slopes: click to add a bank on this side, down to the ground (cyan; hold the snap key for both sides)"));
	}
	else
	{
		RMScreenHint::Show(GetWorld(), NSLOCTEXT("RoadMaker", "SlopeAddCurbHint", "Side Slopes: click to add a bank on this curb, down to the ground (cyan; hold the snap key for all curbs)"));
	}
	if (!PC || !PC->PlayerCameraManager || (Banks.IsEmpty() && !bTooDeep))
	{
		mOverlayMesh->ClearAllMeshSections();
		mOverlayKey = 0;
		return;
	}
	// 1.8.0: the cage is drawn again only when the banks change or the camera moves 3 m (it was every frame: tens of ms
	// on a long road with sloped banks, thousands of lines), and only within 300 m of the camera.
	const FVector Camera = PC->PlayerCameraManager->GetCameraLocation();
	const uint32 OverlayKey = HashCombine(HashCombine(mBanksKey, bTooDeep ? 1u : 2u),
		GetTypeHash(FIntVector(FMath::FloorToInt(Camera.X / 300.f), FMath::FloorToInt(Camera.Y / 300.f), FMath::FloorToInt(Camera.Z / 300.f))));
	if (OverlayKey == mOverlayKey)
	{
		return;
	}
	mOverlayKey = OverlayKey;
	mOverlayMesh->ClearAllMeshSections();
	const float CullSq = FMath::Square(30000.f);
	int32 ViewW = 0, ViewH = 0;
	PC->GetViewportSize(ViewW, ViewH);
	RMOverlayLines::FOverlay O;
	O.Base = GetActorLocation();
	O.Camera = PC->PlayerCameraManager->GetCameraLocation();
	O.WorldPerPixel = 2.f * FMath::Tan(FMath::DegreesToRadians(PC->PlayerCameraManager->GetFOVAngle()) * 0.5f) / FMath::Max(ViewW, 1);
	const FLinearColor Color = bRemove ? FLinearColor(1.f, 0.05f, 0.05f) : FLinearColor(0.f, 0.9f, 1.f);
	// A cage: every triangle's edges (each edge once), in world space, lifted off the surface by the overlay.
	const FTransform& T = mTarget ? mTarget->GetActorTransform() : mTargetX->GetActorTransform();
	TSet<TPair<int32, int32>> Done;
	for (int32 I = 0; I + 2 < Banks.Triangles.Num(); I += 3)
	{
		for (int32 E = 0; E < 3; ++E)
		{
			int32 A = Banks.Triangles[I + E], B = Banks.Triangles[I + (E + 1) % 3];
			if (A > B)
			{
				Swap(A, B);
			}
			bool bSeen = false;
			Done.Add(TPair<int32, int32>(A, B), &bSeen);
			if (!bSeen && FVector::DistSquared(T.TransformPosition(Banks.Vertices[A]), Camera) < CullSq)
			{
				O.Line(T.TransformPosition(Banks.Vertices[A]) - FVector(0.f, 0.f, 8.f), T.TransformPosition(Banks.Vertices[B]) - FVector(0.f, 0.f, 8.f), Color);
			}
		}
	}
	// Too deep: a red line 8 m down from the edge at each such sample.
	if (bTooDeep && mTargetX)
	{
		TArray<FVector> Points;
		mTargetX->GetSlopeWorldPoints(Points);
		for (int32 I = 0; I < Points.Num() && I < mMeasuredLeft.Num(); ++I)
		{
			if (PreviewLeft.IsValidIndex(I) && PreviewLeft[I].Y < 0.f)
			{
				O.Line(Points[I], Points[I] - FVector(0.f, 0.f, ARMBuildableRoad::SlopeMaxDropFor(mKind)), FLinearColor(1.f, 0.05f, 0.05f));
			}
		}
	}
	else if (bTooDeep)
	{
		const float H = mTarget->GetRoadWidth() * 0.5f;
		for (int32 SideIndex = 0; SideIndex < 2; ++SideIndex)
		{
			for (const FVector2D& S : SideIndex == 0 ? PreviewLeft : PreviewRight)
			{
				FRMFrame F;
				if (S.Y < 0.f && mTarget->GetFrameAt(float(S.X), F))
				{
					const FVector Edge = F.Pos + F.Right * (SideIndex == 0 ? -H : H);
					O.Line(Edge, Edge - FVector(0.f, 0.f, ARMBuildableRoad::SlopeMaxDropFor(mKind)), FLinearColor(1.f, 0.05f, 0.05f));
				}
			}
		}
	}
	mOverlayMesh->CreateMeshSection_LinearColor(0, O.Vertices, O.Triangles, TArray<FVector>(), TArray<FVector2D>(), O.Colors, TArray<FProcMeshTangent>(), false);
	if (UMaterialInterface* M = RMOverlayLines::OverlayMaterial())
	{
		mOverlayMesh->SetMaterial(0, M);
	}
	mOverlayMesh->SetRenderCustomDepth(false);
}
