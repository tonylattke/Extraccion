// Edificio.h
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Edificio.generated.h"

UCLASS()
class EXTRACCION_API AEdificio : public AActor
{
    GENERATED_BODY()
public:
    AEdificio();
    virtual void OnConstruction(const FTransform& T) override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere) USceneComponent* Raiz;
    UPROPERTY(VisibleAnywhere) USceneComponent* Pivote;      // esto se escala
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Malla;

    UPROPERTY(EditAnywhere, Category="Edificio") float AlturaMin = 0.5f;  // metros
    UPROPERTY(EditAnywhere, Category="Edificio") float AlturaMax = 40.f;
    UPROPERTY(EditAnywhere, Category="Edificio") float Ancho = 10.f;
    UPROPERTY(EditAnywhere, Category="Edificio") float Velocidad = 8.f;   // m/s
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Edificio") float AlturaObjetivo = 10.f;
    UPROPERTY(BlueprintReadOnly) float AlturaActual = 10.f;
    UPROPERTY(EditAnywhere, Category="Edificio") AActor* ObjetoEncima = nullptr;                        // el orbe

    UFUNCTION(BlueprintCallable) void CambiarAltura(float DeltaMetros);
    UFUNCTION(BlueprintCallable) void FijarAltura(float Metros);
    UFUNCTION(BlueprintPure) FVector GetTecho() const;
};