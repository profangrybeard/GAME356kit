// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "GAME356EditorTools.h"
#include "Animation/BlendSpace.h"

bool UGAME356EditorTools::RebuildBlendSpace(UBlendSpace* BlendSpace)
{
	if (!BlendSpace)
	{
		return false;
	}

	BlendSpace->Modify();
	BlendSpace->ResampleData();
	BlendSpace->MarkPackageDirty();

	const FBlendSpaceData& Data = BlendSpace->GetBlendSpaceData();
	const bool bHasData = Data.Triangles.Num() > 0 || Data.Segments.Num() > 0;
	UE_LOG(LogTemp, Display, TEXT("GAME356EditorTools: Rebuilt %s (%d triangles, %d segments)"),
		*BlendSpace->GetName(), Data.Triangles.Num(), Data.Segments.Num());
	return bHasData;
}
