// Kinds of side slope (1.8.0): the Side Slopes tool's build modes, stored per road side / intersection curb.
#pragma once

#include "CoreMinimal.h"

/** Kinds of side slope (1.8.0, Side Slopes build modes). */
namespace RMSlopeKind
{
	constexpr uint8 Normal = 0;   // 1 : 1.5, down to 8 m
	constexpr uint8 Steep = 1;    // 1 : 0.75, down to 16 m
	constexpr uint8 Straight = 2; // a straight wall down to the ground
	constexpr uint8 Arch = 3;     // a single arch bridge (roads only, both sides): walls down to one flat arch end to end
	constexpr uint8 Bridge = 4;   // an arch bridge on pillars (roads only, both sides): flat arches between pillars
	/** Kinds that are the whole road at once (both sides, roads only). */
	inline bool IsWholeRoad(uint8 Kind) { return Kind == Arch || Kind == Bridge; }
}

/** Which sides (roads: bit 0 left, bit 1 right) or curbs (intersections: bit per curb) are steep / straight. */
struct FRMSlopeKinds
{
	uint32 Steep = 0;
	uint32 Straight = 0;
	uint32 Arch = 0;
	uint32 Bridge = 0;
	uint8 KindOf(int32 Bit) const
	{
		if (Bit < 0 || Bit >= 32)
		{
			return RMSlopeKind::Normal;
		}
		const uint32 B = 1u << Bit;
		return (Bridge & B) ? RMSlopeKind::Bridge : (Arch & B) ? RMSlopeKind::Arch : ((Straight & B) ? RMSlopeKind::Straight : ((Steep & B) ? RMSlopeKind::Steep : RMSlopeKind::Normal));
	}
	/** All of Mask set to Kind (and nothing else). */
	static FRMSlopeKinds All(uint32 Mask, uint8 Kind)
	{
		return FRMSlopeKinds{ Kind == RMSlopeKind::Steep ? Mask : 0u, Kind == RMSlopeKind::Straight ? Mask : 0u, Kind == RMSlopeKind::Arch ? Mask : 0u,
			Kind == RMSlopeKind::Bridge ? Mask : 0u };
	}
	/** Mask's bits cleared from every kind. */
	void Clear(uint32 Mask)
	{
		Steep &= ~Mask;
		Straight &= ~Mask;
		Arch &= ~Mask;
		Bridge &= ~Mask;
	}
	void Add(const FRMSlopeKinds& Other)
	{
		Steep |= Other.Steep;
		Straight |= Other.Straight;
		Arch |= Other.Arch;
		Bridge |= Other.Bridge;
	}
};
