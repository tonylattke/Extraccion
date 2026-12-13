// Combate.h - utilidades compartidas por Jugador y NPC
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"

namespace Combate
{
    // Reproduce una animación suelta en el slot "DefaultSlot" del Anim Blueprint (sin crear montajes)
    inline void Reproducir(ACharacter* Personaje, UAnimSequenceBase* Anim, float Velocidad = 1.f)
    {
        if (!Personaje || !Anim) 
            return;
            
        if (UAnimInstance* AI = Personaje->GetMesh()->GetAnimInstance())
            AI->PlaySlotAnimationAsDynamicMontage(Anim, TEXT("DefaultSlot"), 0.1f, 0.2f, Velocidad);
    }

    inline UAnimSequenceBase* AlAzar(const TArray<UAnimSequenceBase*>& Lista)
    {
        return Lista.Num() > 0 ? Lista[FMath::RandRange(0, Lista.Num() - 1)] : nullptr;
    }

    // Cae como muñeco de trapo
    inline void Ragdoll(ACharacter* Personaje)
    {
        if (!Personaje) 
            return;

        Personaje->GetCharacterMovement()->DisableMovement();
        Personaje->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        USkeletalMeshComponent* Malla = Personaje->GetMesh();
        Malla->SetCollisionProfileName(TEXT("Ragdoll"));
        Malla->SetSimulatePhysics(true);
    }

    // Carga una animación por ruta en un constructor
    template <typename T>
    T* Cargar(const TCHAR* Ruta)
    {
        ConstructorHelpers::FObjectFinder<T> Buscador(Ruta);
        return Buscador.Succeeded() ? Buscador.Object : nullptr;
    }
}
