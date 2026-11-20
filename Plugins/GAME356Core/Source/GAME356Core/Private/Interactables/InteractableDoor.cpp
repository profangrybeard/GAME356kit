// Copyright (c) 2026 Tim Lindsey. SPDX-License-Identifier: MIT

#include "Interactables/InteractableDoor.h"
#include "Components/KeyInventoryComponent.h"
#include "TimerManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/OverlapResult.h"

AInteractableDoor::AInteractableDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Only tick when animating

	InteractionPrompt = FText::FromString("Open");
	bIsReusable = true;
}

void AInteractableDoor::BeginPlay()
{
	Super::BeginPlay();

	// Initialize prompt based on lock type and state
	UpdateDoorPrompt();

	// Initialize state based on bIsActive (allows level designers to place pre-opened doors)
	if (bIsActive)
	{
		DoorState = EDoorState::Open;
		CurrentOpenProgress = 1.0f;
		UpdateDoorPrompt();
	}
}

void AInteractableDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsAnimating())
	{
		UpdateDoorAnimation(DeltaTime);
	}
}

void AInteractableDoor::OnInteract_Implementation(AActor* InteractingActor)
{
	// Handle different lock types
	switch (LockType)
	{
	case EDoorLockType::Locked:
		// Try to unlock with key
		if (TryUnlockWithKey(InteractingActor))
		{
			// Successfully unlocked, now open
			ToggleDoor(InteractingActor);
		}
		else
		{
			// Still locked
			OnDoorLocked(InteractingActor);
		}
		return;

	case EDoorLockType::Barred:
		OnDoorBarred(InteractingActor);
		return;

	case EDoorLockType::Decorative:
		OnDoorDecorative(InteractingActor);
		return;

	case EDoorLockType::None:
	default:
		ToggleDoor(InteractingActor);
		break;
	}
}

bool AInteractableDoor::CanInteract_Implementation(AActor* InteractingActor) const
{
	// Can always interact (even if locked - we handle that in OnInteract)
	return bIsEnabled;
}

void AInteractableDoor::OpenDoor(AActor* InteractingActor)
{
	// Opening wins over any pending CloseWhenClear
	CancelCloseRetry();

	// Already fully open?
	if (DoorState == EDoorState::Open)
	{
		return;
	}

	LastInteractingActor = InteractingActor;

	// CRITICAL: Only calculate direction when starting from FULLY CLOSED state
	// This prevents the classic door direction-flip bug:
	// 1. Player opens door from side A (direction = +1, door swings to +90)
	// 2. Player walks through to side B
	// 3. Player closes door (direction still +1, animates back to 0)
	// 4. Player reopens from side B
	// BUG: Without this check, direction recalculates to -1 while progress is near 0,
	//      causing GetCurrentAngle() to flip sign and the door to snap/teleport
	// FIX: Only recalculate direction when fully closed
	if (DoorState == EDoorState::Closed)
	{
		// For paired doors or when FixedOpenDirection is set, use the fixed direction
		// This ensures double doors always open outward from center
		// Measure which side of the hinge the panel is on while the door is still closed
		PanelSideSign = CalculatePanelSideSign();

		if (FixedOpenDirection != 0)
		{
			CurrentOpenDirectionSign = FixedOpenDirection;
		}
		else
		{
			CurrentOpenDirectionSign = CalculateOpenDirection(InteractingActor);
		}
	}
	// When interrupting a close, keep the existing direction - door continues same way

	// Handle interrupt (was closing, now opening)
	if (DoorState == EDoorState::Closing)
	{
		OnDoorInterrupted(true);
	}
	else
	{
		OnDoorStartOpen();
	}

	// Set up animation
	DoorState = EDoorState::Opening;
	AnimationStartProgress = CurrentOpenProgress;
	AnimationTargetProgress = 1.0f;
	AnimationTimer = 0.0f;

	// Enable tick for animation
	SetActorTickEnabled(true);

	// Cancel any pending auto-close
	GetWorldTimerManager().ClearTimer(AutoCloseTimerHandle);

	// Update interaction prompt
	UpdateDoorPrompt();

	// Handle paired door - it uses its own FixedOpenDirection
	if (PairedDoor && !bIsProcessingPairedDoor)
	{
		PairedDoor->bIsProcessingPairedDoor = true;
		PairedDoor->OpenDoor(InteractingActor);
		PairedDoor->bIsProcessingPairedDoor = false;
	}
}

void AInteractableDoor::CloseDoor()
{
	// Already fully closed?
	if (DoorState == EDoorState::Closed)
	{
		return;
	}

	// Check if something is blocking the door (check both doors for double doors)
	if (bCheckForBlocking && !bIsProcessingPairedDoor)
	{
		AActor* BlockingActor = GetBlockingActorIncludingPaired();
		if (BlockingActor)
		{
			OnDoorBlocked(BlockingActor);
			return; // Cannot close - something is in the way
		}
	}

	// Handle interrupt (was opening, now closing)
	if (DoorState == EDoorState::Opening)
	{
		OnDoorInterrupted(false);
	}
	else
	{
		OnDoorStartClose();
	}

	// Set up animation
	DoorState = EDoorState::Closing;
	AnimationStartProgress = CurrentOpenProgress;
	AnimationTargetProgress = 0.0f;
	AnimationTimer = 0.0f;

	// Enable tick for animation
	SetActorTickEnabled(true);

	// Cancel any pending auto-close
	GetWorldTimerManager().ClearTimer(AutoCloseTimerHandle);

	// Update interaction prompt
	UpdateDoorPrompt();

	// Handle paired door
	if (PairedDoor && !bIsProcessingPairedDoor)
	{
		PairedDoor->bIsProcessingPairedDoor = true;
		PairedDoor->CloseDoor();
		PairedDoor->bIsProcessingPairedDoor = false;
	}
}

void AInteractableDoor::ToggleDoor(AActor* InteractingActor)
{
	// Cooldown check to prevent spam-induced state confusion
	float CurrentTime = GetWorld()->GetTimeSeconds();
	if (LastInteractionTime >= 0 && (CurrentTime - LastInteractionTime) < InteractionCooldown)
	{
		return; // Too soon, ignore this interaction
	}
	LastInteractionTime = CurrentTime;

	if (DoorState == EDoorState::Closed || DoorState == EDoorState::Closing)
	{
		OpenDoor(InteractingActor);
	}
	else
	{
		CloseDoor();
	}
}

void AInteractableDoor::SetLockType(EDoorLockType NewLockType)
{
	if (LockType != NewLockType)
	{
		LockType = NewLockType;
		UpdateDoorPrompt();
		OnLockTypeChanged(NewLockType);
	}
}

void AInteractableDoor::UnlockDoor()
{
	SetLockType(EDoorLockType::None);
	OnDoorUnlocked(LastInteractingActor);
}

void AInteractableDoor::LockDoor()
{
	SetLockType(EDoorLockType::Locked);
}

void AInteractableDoor::BarDoor()
{
	SetLockType(EDoorLockType::Barred);
}

bool AInteractableDoor::TryUnlockWithKey(AActor* KeyHolder)
{
	if (LockType != EDoorLockType::Locked)
	{
		return LockType == EDoorLockType::None; // Already unlocked or can't be unlocked with key
	}

	if (RequiredKeyTag.IsNone() || DoesActorHaveKey(KeyHolder))
	{
		if (bStayUnlocked)
		{
			LockType = EDoorLockType::None;
			UpdateDoorPrompt();
		}
		OnDoorUnlocked(KeyHolder);
		return true;
	}

	return false;
}

void AInteractableDoor::UpdateDoorPrompt()
{
	// Lock type takes priority for prompt
	switch (LockType)
	{
	case EDoorLockType::Locked:
		InteractionPrompt = LockedPrompt;
		break;
	case EDoorLockType::Barred:
		InteractionPrompt = BarredPrompt;
		break;
	case EDoorLockType::Decorative:
		InteractionPrompt = DecorativePrompt;
		break;
	case EDoorLockType::None:
	default:
		// Show open/close based on current state
		InteractionPrompt = (DoorState == EDoorState::Open || DoorState == EDoorState::Opening) ? ClosePrompt : OpenPrompt;
		break;
	}
}

bool AInteractableDoor::DoesActorHaveKey_Implementation(AActor* Actor) const
{
	// Default implementation: check actor tags and KeyInventoryComponent
	if (!Actor || RequiredKeyTag.IsNone())
	{
		return false;
	}

	// Check actor tags (original behavior, backward compatible)
	if (Actor->ActorHasTag(RequiredKeyTag))
	{
		return true;
	}

	// Check KeyInventoryComponent (works with InteractablePickup system)
	UKeyInventoryComponent* Inventory = Actor->FindComponentByClass<UKeyInventoryComponent>();
	if (!Inventory)
	{
		UE_LOG(LogTemp, Warning, TEXT("InteractableDoor [%s]: No KeyInventoryComponent found on %s (%s). "
			"Key check failed. Make sure your character has a KeyInventoryComponent or inherits from PlayerCharacterBase."),
			*GetName(), *Actor->GetName(), *Actor->GetClass()->GetName());
		return false;
	}

	if (Inventory->HasKey(RequiredKeyTag))
	{
		return true;
	}

	UE_LOG(LogTemp, Log, TEXT("InteractableDoor [%s]: %s has KeyInventoryComponent but does NOT have key '%s'. Keys held: %d"),
		*GetName(), *Actor->GetName(), *RequiredKeyTag.ToString(), Inventory->GetKeyCount());

	// Override this in Blueprint for custom inventory system integration
	return false;
}

float AInteractableDoor::GetCurrentAngle() const
{
	return OpenAngle * CurrentOpenProgress * CurrentOpenDirectionSign;
}

int32 AInteractableDoor::CalculateOpenDirection(AActor* InteractingActor) const
{
	// Step 1: which side should the panel swing to? 1 = the door's front (forward/X) side, -1 = back side.
	int32 SwingSide = 1;
	const bool bActorInFront = InteractingActor &&
		FVector::DotProduct(InteractingActor->GetActorLocation() - GetActorLocation(), GetActorForwardVector()) > 0;

	switch (OpenDirection)
	{
	case EDoorOpenDirection::Forward:
		SwingSide = 1;
		break;

	case EDoorOpenDirection::Backward:
		SwingSide = -1;
		break;

	case EDoorOpenDirection::TowardPlayer:
		SwingSide = InteractingActor ? (bActorInFront ? 1 : -1) : 1;
		break;

	case EDoorOpenDirection::BothWays:
	case EDoorOpenDirection::AwayFromPlayer:
	default:
		SwingSide = InteractingActor ? (bActorInFront ? -1 : 1) : 1;
		break;
	}

	// Step 2: turn the swing side into a rotation direction.
	// A positive yaw moves a panel that extends along -Y toward +X, and a panel along +Y toward -X.
	// So the yaw sign depends on which side of the hinge the panel is on (left-hand vs right-hand doors).
	int32 YawSign = -PanelSideSign * SwingSide;
	if (bInvertSwing)
	{
		YawSign = -YawSign;
	}
	return YawSign;
}

int32 AInteractableDoor::CalculatePanelSideSign() const
{
	// Bounds of everything visible or collidable on this door, in the door's local space.
	// Only meaningful while closed: once the panel rotates, it sits on the X axis instead.
	const FBox LocalBounds = CalculateComponentsBoundingBoxInLocalSpace(/*bNonColliding=*/true);
	if (!LocalBounds.IsValid)
	{
		return -1;
	}

	const double CenterY = LocalBounds.GetCenter().Y;
	constexpr double Tolerance = 1.0; // cm; a panel centered on the hinge line gives no clear answer
	if (CenterY > Tolerance)
	{
		return 1;
	}
	return -1;
}

void AInteractableDoor::UpdateDoorAnimation(float DeltaTime)
{
	AnimationTimer += DeltaTime;

	// Calculate animation progress (0 to 1 for this animation segment)
	float AnimationAlpha = FMath::Clamp(AnimationTimer / OpenDuration, 0.0f, 1.0f);

	// Apply curve if available
	if (AnimationCurve)
	{
		AnimationAlpha = AnimationCurve->GetFloatValue(AnimationAlpha);
	}
	else
	{
		// Default: smooth ease in/out
		AnimationAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, AnimationAlpha, 2.0f);
	}

	// Interpolate between start and target progress
	CurrentOpenProgress = FMath::Lerp(AnimationStartProgress, AnimationTargetProgress, AnimationAlpha);

	// Notify Blueprint
	OnDoorAngleChanged(GetCurrentAngle(), CurrentOpenProgress);

	// Check if animation complete
	if (AnimationTimer >= OpenDuration)
	{
		// Snap to final value
		CurrentOpenProgress = AnimationTargetProgress;

		// Disable tick first: reporting the new state below can make a linked interactable
		// start this door moving again, and that must not be switched off afterward.
		SetActorTickEnabled(false);

		if (DoorState == EDoorState::Opening)
		{
			DoorState = EDoorState::Open;
			OnDoorFullyOpen();

			// Start auto-close timer if enabled
			if (bAutoClose)
			{
				GetWorldTimerManager().SetTimer(
					AutoCloseTimerHandle,
					this,
					&AInteractableDoor::OnAutoCloseTimer,
					AutoCloseDelay,
					false
				);
			}

			ReportDoorState(true);
		}
		else if (DoorState == EDoorState::Closing)
		{
			DoorState = EDoorState::Closed;
			OnDoorFullyClosed();

			ReportDoorState(false);
		}
	}
}

void AInteractableDoor::ReportDoorState(bool bNowOpen)
{
	// Goes through SetActive like every other interactable, so a fully open/closed door
	// fires OnStateChanged, broadcasts OnActiveStateChanged (sequence gates listen to this)
	// and updates its own LinkedInteractables.
	//
	// A master in default (mirror) link mode can set bIsActive on a door without moving it, so the
	// flag may already read "open" on a closed door. The door physically reaching open/closed is the
	// truth, so force the change through even if the flag already matches.
	// A door that finished opening while a close is pending (blocked, retrying) is about to close
	// again. Don't announce "open" and flip linked interactables back.
	if (bNowOpen && bWantsClose)
	{
		return;
	}

	TGuardValue<bool> ReportingGuard(bIsReportingState, true);
	bIsActive = !bNowOpen;
	SetActive(bNowOpen);
}

void AInteractableDoor::OnStateChanged_Implementation(bool bNewActive)
{
	Super::OnStateChanged_Implementation(bNewActive); // activate/deactivate sounds

	// Our own finished open/close is being announced: nothing to do
	if (bIsReportingState)
	{
		return;
	}

	// Something else (a linked lever, sequence gate, dialogue choice, Blueprint SetActive) set our state.
	// "On" means open. A link is the mechanism, so it works on Locked and Barred doors too.
	// Decorative doors never open.
	if (LockType == EDoorLockType::Decorative)
	{
		return;
	}

	if (bNewActive)
	{
		CancelCloseRetry();
		if (DoorState != EDoorState::Open && DoorState != EDoorState::Opening)
		{
			OpenDoor(LastInteractor.Get());
		}
	}
	else if (DoorState != EDoorState::Closed && DoorState != EDoorState::Closing)
	{
		CloseWhenClear();
	}
}

void AInteractableDoor::CloseWhenClear()
{
	CloseDoor();
	if (DoorState == EDoorState::Closed || DoorState == EDoorState::Closing)
	{
		CancelCloseRetry();
		return;
	}

	// Something is in the doorway. Try again shortly.
	bWantsClose = true;
	if (!GetWorldTimerManager().IsTimerActive(CloseRetryTimerHandle))
	{
		GetWorldTimerManager().SetTimer(CloseRetryTimerHandle, this, &AInteractableDoor::RetryClose, 0.25f, /*bLoop=*/true);
	}
}

void AInteractableDoor::RetryClose()
{
	if (!bWantsClose)
	{
		CancelCloseRetry();
		return;
	}

	CloseDoor();
	if (DoorState == EDoorState::Closed || DoorState == EDoorState::Closing)
	{
		CancelCloseRetry();
	}
}

void AInteractableDoor::CancelCloseRetry()
{
	bWantsClose = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CloseRetryTimerHandle);
	}
}

bool AInteractableDoor::IsAreaClearForClose() const
{
	if (!bAutoCloseRequiresClear)
	{
		return true;
	}

	// Sphere overlap check for pawns near the door (same pattern as GetBlockingActor)
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	if (PairedDoor)
	{
		QueryParams.AddIgnoredActor(PairedDoor);
	}

	bool bHit = GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		FCollisionObjectQueryParams(ECollisionChannel::ECC_Pawn),
		FCollisionShape::MakeSphere(AutoCloseClearRadius),
		QueryParams
	);

	return !bHit;
}

void AInteractableDoor::OnAutoCloseTimer()
{
	if (DoorState != EDoorState::Open)
	{
		return; // Not open anymore
	}

	if (!IsAreaClearForClose())
	{
		// Someone nearby, try again later
		GetWorldTimerManager().SetTimer(
			AutoCloseTimerHandle,
			this,
			&AInteractableDoor::OnAutoCloseTimer,
			1.0f, // Check again in 1 second
			false
		);
		return;
	}

	CloseDoor();
}

AActor* AInteractableDoor::GetBlockingActor() const
{
	if (!bCheckForBlocking)
	{
		return nullptr;
	}

	// Calculate check position in world space
	// Offset is in local space, with X being forward (toward swing area)
	// We flip the offset based on which direction the door opened
	FVector LocalOffset = BlockingCheckOffset;
	LocalOffset.X *= GetSwingSideSign(); // Check on the side the door swung to

	FVector CheckLocation = GetActorLocation() + GetActorTransform().TransformVector(LocalOffset);

	// Sphere overlap check for pawns
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	if (PairedDoor)
	{
		QueryParams.AddIgnoredActor(PairedDoor);
	}

	bool bHit = GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		CheckLocation,
		FQuat::Identity,
		FCollisionObjectQueryParams(ECollisionChannel::ECC_Pawn),
		FCollisionShape::MakeSphere(BlockingCheckRadius),
		QueryParams
	);

	if (bHit)
	{
		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (Overlap.GetActor())
			{
				return Overlap.GetActor();
			}
		}
	}

	return nullptr;
}

AActor* AInteractableDoor::GetBlockingActorIncludingPaired() const
{
	// Check this door first
	AActor* Blocker = GetBlockingActor();
	if (Blocker)
	{
		return Blocker;
	}

	// Check paired door if it exists
	if (PairedDoor && PairedDoor->bCheckForBlocking)
	{
		return PairedDoor->GetBlockingActor();
	}

	return nullptr;
}
