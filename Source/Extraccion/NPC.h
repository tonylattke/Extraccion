// NPC.h
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Engine/TimerHandle.h"
#include "NPC.generated.h"

class UAnimSequenceBase;

UCLASS()
class EXTRACCION_API ANPC : public ACharacter
{
    GENERATED_BODY()
public:
    ANPC();
    virtual void Tick(float DeltaTime) override;
    virtual float TakeDamage(float Danio, struct FDamageEvent const& Evento,
                             AController* Instigador, AActor* Causante) override;

    UPROPERTY(EditAnywhere, Category="NPC") float DistanciaVision = 2500.f; // cm
    UPROPERTY(EditAnywhere, Category="NPC") float AnguloVision = 60.f;      // medio cono
    UPROPERTY(EditAnywhere, Category="NPC") float Vida = 30.f;

    UPROPERTY(EditAnywhere, Category="Combate") float DanioAtaque = 10.f;
    UPROPERTY(EditAnywhere, Category="Combate") float AlcanceAtaque = 160.f;     // cm
    UPROPERTY(EditAnywhere, Category="Combate") float TiempoEntreGolpes = 1.5f;  // s
    UPROPERTY(EditAnywhere, Category="Combate") float RetrasoImpacto = 0.35f;    // s, cuando el puño llega
    UPROPERTY(EditAnywhere, Category="Combate") TArray<UAnimSequenceBase*> AnimacionesGolpe;
    UPROPERTY(EditAnywhere, Category="Combate") UAnimSequenceBase* AnimacionDolor = nullptr;

    // Velocidad persiguiendo: de Min (caos 0) a Max (caos 100)
    UPROPERTY(EditAnywhere, Category="Combate") float VelocidadLocoMin = 400.f; // cm/s
    UPROPERTY(EditAnywhere, Category="Combate") float VelocidadLocoMax = 650.f; // cm/s

    UPROPERTY(BlueprintReadOnly) bool bLoco = false;
    UPROPERTY(BlueprintReadOnly) bool bMuerto = false;

    UFUNCTION(BlueprintCallable) bool PuedeVer(AActor* Objetivo) const;
    UFUNCTION(BlueprintCallable) void Enloquecer();
    // Caos01 = caos de 0 a 1
    UFUNCTION(BlueprintCallable) void ActualizarVelocidad(float Caos01);
    UFUNCTION(BlueprintImplementableEvent) void AlEnloquecer(); // cambia color en BP

private:
    float Temporizador = 0.f;
    float EsperaAtaque = 0.f;
    FTimerHandle TimerImpacto;
    void Pasear();
    void Perseguir(float DeltaTime);
    void Atacar(APawn* Jugador);
    void Morir();
};
