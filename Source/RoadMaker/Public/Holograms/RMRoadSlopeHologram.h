// Side Slopes tool (1.6.0, build menu Road Tools > Edit road): turns the bank on the aimed side of a road or walking
// path on or off (each side on its own: the player decides; other roads are ignored), or an intersection curb's (a run
// between two road mouths). Snap key held: every side / every curb at once.
// Aim at one: a cyan cage shows the banks it would get (from its edges down to the terrain, 1 : 1.5, at most 8 m;
// none where it meets the ground or another road), a red one the banks it would lose. Click to switch. The banks are
// part of the road (its concrete, solid), measured once on the server and saved (ARMBuildableRoad::SetSlopeSides).
#pragma once

#include "CoreMinimal.h"
#include "Hologram/FGBuildableHologram.h"
#include "RMGeometry.h"
#include "Buildables/RMSlopeKinds.h"
#include "RMRoadSlopeHologram.generated.h"

class UProceduralMeshComponent;
class UFGHologramBuildModeDescriptor;
class UFGBuildGunModeDescriptor;
class ARMBuildableRoad;
class ARMBuildableIntersection;

UCLASS()
class ROADMAKER_API ARMRoadSlopeHologram : public AFGBuildableHologram
{
	GENERATED_BODY()

public:
	ARMRoadSlopeHologram();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual bool IsValidHitResult(const FHitResult& hitResult) const override;
	virtual bool TrySnapToActor(const FHitResult& hitResult) override { return false; }
	virtual void SetHologramLocationAndRotation(const FHitResult& hitResult) override;
	virtual bool DoMultiStepPlacement(bool isInputFromARelease) override { return true; }
	virtual void CheckValidPlacement() override;
	virtual int32 GetBaseCostMultiplier() const override { return 1; }
	virtual AActor* Construct(TArray<AActor*>& out_children, FNetConstructionID constructionID) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void BeginPlay() override;
	virtual void GetSupportedBuildModes_Implementation(TArray<TSubclassOf<UFGBuildGunModeDescriptor>>& out_buildmodes) const override;

	/** Build modes (1.8.0): normal banks (1 : 1.5, down to 8 m; the default), steep ones (1 : 0.75, down to 16 m) and
	 *  straight walls (straight down to the ground, within 100 m; refused where there is none). */
	UPROPERTY(EditDefaultsOnly, Category = "Road Maker")
	TSubclassOf<UFGHologramBuildModeDescriptor> mBuildModeSlopeNormal;
	UPROPERTY(EditDefaultsOnly, Category = "Road Maker")
	TSubclassOf<UFGHologramBuildModeDescriptor> mBuildModeSlopeSteep;
	UPROPERTY(EditDefaultsOnly, Category = "Road Maker")
	TSubclassOf<UFGHologramBuildModeDescriptor> mBuildModeSlopeStraight;
	/** Single arch bridge (roads only, both sides at once). */
	UPROPERTY(EditDefaultsOnly, Category = "Road Maker")
	TSubclassOf<UFGHologramBuildModeDescriptor> mBuildModeSlopeArch;
	/** Arch bridge on pillars (roads only, both sides at once). */
	UPROPERTY(EditDefaultsOnly, Category = "Road Maker")
	TSubclassOf<UFGHologramBuildModeDescriptor> mBuildModeSlopeBridge;

protected:
	void RebuildOverlay();

	UPROPERTY(VisibleAnywhere, Category = "Road Maker")
	UProceduralMeshComponent* mOverlayMesh;

	/** Road (or intersection) to switch. Sent to the server with the click. */
	UPROPERTY(Replicated, CustomSerialization)
	ARMBuildableRoad* mTarget = nullptr;
	UPROPERTY(Replicated, CustomSerialization)
	ARMBuildableIntersection* mTargetX = nullptr;
	/** Road: the side aimed at (0 left, 1 right), whose bank the click switches. Sent to the server with the click. */
	UPROPERTY(Replicated, CustomSerialization)
	int32 mSide = 0;
	/** Intersection: the curb aimed at (run between two mouths). */
	UPROPERTY(Replicated, CustomSerialization)
	int32 mRun = 0;
	/** Snap key held: every side of the road / every curb of the intersection at once. */
	UPROPERTY(Replicated, CustomSerialization)
	bool mAll = false;
	bool HasTarget() const { return mTarget || mTargetX; }
	/** Whether the aimed side / curb has a bank now. */
	bool TargetHasSlopes() const;
	/** That bank's kind (RMSlopeKind). */
	uint8 TargetKind() const;
	/** The click removes: the aimed bank is of the build mode's kind. A bank of another kind is changed to it. */
	bool IsRemoving() const { return TargetHasSlopes() && TargetKind() == mKind; }
	/** The target's kinds of bank now, and after the click. */
	FRMSlopeKinds CurrentKinds() const;
	FRMSlopeKinds NewKinds() const;
	/** The build mode's kind of bank (RMSlopeKind). Sent to the server with the click. */
	UPROPERTY(Replicated, CustomSerialization)
	uint8 mKind = 0;
	/** The sides / curbs the click switches, the target's mask now, and the mask after the click. */
	uint32 RequestedMask() const;
	uint32 CurrentMask() const;
	uint32 NewMask() const;

	/** The banks the aimed road would get, measured once per road (and again when it changes); an intersection's in Left. */
	TWeakObjectPtr<AActor> mMeasuredFor;
	uint32 mMeasuredKey = 0;
	TArray<FVector2D> mMeasuredLeft;
	/** The aimed road's frames (side picking) and the cage's banks, kept while nothing they depend on changes. */
	TArray<FRMFrame> mTargetFrames;
	uint32 mTargetFramesKey = 0;
	FRMMesh mBanksCache;
	uint32 mBanksKey = 0;
	/** What the cage was last drawn for (banks, camera place): drawn again only when it changes. */
	uint32 mOverlayKey = 0;
	TArray<FVector2D> mPreviewLeftCache, mPreviewRightCache;
	TArray<FVector2D> mMeasuredRight;
};
