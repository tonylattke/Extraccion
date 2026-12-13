// Orbe.h
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Orbe.generated.h"

UCLASS()
class EXTRACCION_API AOrbe : public AActor
{
    GENERATED_BODY()
public:
    AOrbe();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere) class USphereComponent* Esfera;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Malla;

    UFUNCTION() void AlTocar(UPrimitiveComponent* Comp, AActor* Otro, UPrimitiveComponent* OtroComp,
                             int32 Indice, bool bBarrido, const FHitResult& Hit);
};