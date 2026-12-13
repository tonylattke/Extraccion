// ModoCiudad.h
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ModoCiudad.generated.h"

class AEdificio; class AOrbe; class ANPC;

UCLASS()
class EXTRACCION_API AModoCiudad : public AGameModeBase
{
    GENERATED_BODY()
public:
    AModoCiudad();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(EditAnywhere, Category="Ciudad") TSubclassOf<AEdificio> ClaseEdificio;
    UPROPERTY(EditAnywhere, Category="Ciudad") TSubclassOf<AOrbe> ClaseOrbe;
    UPROPERTY(EditAnywhere, Category="Ciudad") TSubclassOf<ANPC> ClaseNPC;
    UPROPERTY(EditAnywhere, Category="Ciudad") int32 Cuadras = 10;
    UPROPERTY(EditAnywhere, Category="Ciudad") float TamCuadra = 1500.f; // 10 m edificio + 5 m calle
    UPROPERTY(EditAnywhere, Category="Ciudad") int32 NumNPCs = 100;
    UPROPERTY(EditAnywhere, Category="Ciudad") float CaosPorAccion = 10.f;

    // Refuerzos: con caos 100, esta fracción de los NPC vivos te persigue
    UPROPERTY(EditAnywhere, Category="Caos") float FraccionPerseguidoresMax = 0.5f;
    // Cada cuánto se revisa si hay que mandar más NPC a por ti
    UPROPERTY(EditAnywhere, Category="Caos") float IntervaloRefuerzos = 2.f; // s
    // Máximo de NPC nuevos que se suman en cada revisión
    UPROPERTY(EditAnywhere, Category="Caos") int32 RefuerzosPorRevision = 3;
    
    /* 0  - In Game
     * -1 - Perdiste
     *  1 - Ganaste
     */
    UPROPERTY(BlueprintReadOnly, Category="Ciudad") int32 EstadoActual = 0;

    UPROPERTY(BlueprintReadOnly) float Caos = 0.f;   // 0 a 100
    UPROPERTY(BlueprintReadOnly) FString Mensaje;
    UPROPERTY(BlueprintReadOnly) bool bTerminado = false;

    UFUNCTION(BlueprintCallable) void ReportarAccion(AActor* Autor);
    UFUNCTION(BlueprintCallable) void Ganar();
    UFUNCTION(BlueprintCallable) void Perder();

private:
    UPROPERTY() TArray<ANPC*> NPCs;
    void Terminar(const FString& Texto);
    void Reiniciar();
    void LlamarRefuerzos();
    float EsperaRefuerzos = 0.f;
};