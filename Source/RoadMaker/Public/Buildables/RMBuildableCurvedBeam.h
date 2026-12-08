// Curved beam (1.8.0, issue #15): the game's Painted Beam bent along a quadratic Bezier curve. It leaves its base
// straight out of the surface it was placed on and arrives straight into the surface of its end, like the game's beam
// leaves its base; each end has its own roll (scroll), and the beam twists evenly between them, at most half a turn
// either way (the shortest way round: the turns the player scrolled through are not counted).
// Actor space: the base at the origin, the beam leaving along +X, the base's "up" (its roll) along +Z. Saved: the end
// point, the curve's control point and the end's up (actor space); the parts are rebuilt from them. The visible parts
// are the game's own beam mesh and materials on spline meshes (one per tile of the mesh); an invisible procedural mesh
// of boxes along the curve gives the collision.
#pragma once

#include "CoreMinimal.h"
#include "Buildables/RMBuildableProcedural.h"
#include "RMBuildableCurvedBeam.generated.h"

class USplineMeshComponent;
class UStaticMesh;

/** The game beam's mesh and how it lies in its actor (read from the game beam's class at run time). */
struct ROADMAKER_API FRMGameBeamMesh
{
	UStaticMesh* Mesh = nullptr;
	TArray<UMaterialInterface*> Materials;
	/** Spline mesh forward axis (0 X, 1 Y, 2 Z): the mesh axis along the beam. */
	uint8 ForwardAxis = 0;
	/** Mesh length along the beam (cm): one tile. */
	float TileLength = 400.f;
	/** Half the beam's thickness across (cm), both ways (collision, the hologram's offset). */
	FVector2D HalfSection = FVector2D(25.f, 25.f);
	/** Roll (radians) that turns the mesh's own up onto the beam's up; offset centring its section on the curve. */
	float RollOffset = 0.f;
	FVector2D SectionOffset = FVector2D::ZeroVector;
	bool IsValid() const { return Mesh != nullptr; }
};

UCLASS()
class ROADMAKER_API ARMBuildableCurvedBeam : public ARMBuildableProcedural
{
	GENERATED_BODY()

public:
	ARMBuildableCurvedBeam(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void RebuildMesh() override;
	virtual void GetBlueprintPreviewParts(TArray<UStaticMeshComponent*>& Out) const override;

	/** Server, before the beam finishes spawning: the shape in actor space (see the file comment). */
	void SetShape(const FVector& End, const FVector& Control, const FVector& EndUp);

	/** The game beam this one looks like (set on the class by the asset script: Build_Beam_Painted). */
	UPROPERTY(EditDefaultsOnly, Category = "Road Maker")
	TSubclassOf<AFGBuildable> mGameBeamClass;

	/** The game beam's mesh for BeamClass (cached per class); invalid if it can't be read. */
	static const FRMGameBeamMesh& GetGameBeamMesh(TSubclassOf<AFGBuildable> BeamClass);

	/**
	 * Frames along the beam in actor space every Step cm or less (at least 8 pieces): position, direction, and up with
	 * the twist spread evenly along the length. EndUp need not be square to the end direction.
	 */
	static void SampleFrames(const FVector& End, const FVector& Control, const FVector& EndUp, TArray<FRMFrame>& Out, float Step = 50.f);

	/**
	 * The curve's control point for a beam from the origin leaving along +X to End, arriving along EndDir (pointing
	 * into the end's surface): where the two straight lines come closest, kept between a tenth of and twice the
	 * distance; lines that miss each other badly (parallel, or pointing apart) get a point at half the distance out
	 * of each end.
	 */
	static FVector ControlPoint(const FVector& End, const FVector& EndDir);

	/** The beam's length along its curve (cm). */
	static float CurveLength(const FVector& End, const FVector& Control);

	/** Places the game beam mesh on spline meshes along the curve (making or dropping parts as needed). */
	static void PlaceParts(AActor* Owner, USceneComponent* Parent, const FRMGameBeamMesh& Beam, const TArray<FRMFrame>& Frames,
		TArray<TObjectPtr<USplineMeshComponent>>& Parts);

	/** Boxes along the curve: collision, and the hologram's shape when the game mesh is missing. */
	static void BuildBoxes(const TArray<FRMFrame>& Frames, const FVector2D& HalfSection, FRMMesh& Out);

	/** Recipe units: one per 4 m along the curve, like the game's beams. */
	static int32 CostUnits(float Length) { return FMath::Max(1, FMath::CeilToInt(Length / CostLength)); }
	static constexpr float CostLength = 400.f;
	static constexpr float MinLength = 100.f;
	static constexpr float MaxLength = 6400.f;

protected:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USplineMeshComponent>> mParts;

	UFUNCTION()
	void OnRep_Shape() { RebuildMesh(); }

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Shape)
	FVector mEnd = FVector(400.f, 0.f, 0.f);

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Shape)
	FVector mControl = FVector(200.f, 0.f, 0.f);

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Shape)
	FVector mEndUp = FVector::UpVector;
};
