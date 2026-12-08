// Kinds of side slope (1.8.0): the Side Slopes tool's build modes, stored per road side / intersection curb.
#pragma once

#include "CoreMinimal.h"

/** Kinds of side slope (1.8.0, Side Slopes build modes). */
namespace RMSlopeKind
{
	constexpr uint8 Normal = 0;   // 1 : 1.5, down to 8 m
	constexpr uint8 Steep = 1;    // 1 : 0.75, down to 16 m
	constexpr uint8 Straight = 2; // a straight wall down to the ground
}

/** Which sides (roads: bit 0 left, bit 1 right) or curbs (intersections: bit per curb) are steep / straight. */
struct FRMSlopeKinds
{
	uint32 Steep = 0;
	uint32 Straight = 0;
	uint8 KindOf(int32 Bit) const
	{
		if (Bit < 0 || Bit >= 32)
		{
			return RMSlopeKind::Normal;
		}
		return (Straight & (1u << Bit)) ? RMSlopeKind::Straight : ((Steep & (1u << Bit)) ? RMSlopeKind::Steep : RMSlopeKind::Normal);
	}
	/** All of Mask set to Kind (and nothing else). */
	static FRMSlopeKinds All(uint32 Mask, uint8 Kind)
	{
		return FRMSlopeKinds{ Kind == RMSlopeKind::Steep ? Mask : 0u, Kind == RMSlopeKind::Straight ? Mask : 0u };
	}
};
