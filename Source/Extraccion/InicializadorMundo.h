// InicializadorMundo.h
// Al empezar el nivel reparte al azar: alturas de los edificios, el orbe y los NPC.
// Colócalo una vez en el nivel (crear_ciudad.py lo hace). Si falta, AModoCiudad crea uno.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InicializadorMundo.generated.h"

class AEdificio;

UCLASS()
class EXTRACCION_API AInicializadorMundo : public AActor
{
    GENERATED_BODY()
public:
    AInicializadorMundo();
    virtual void BeginPlay() override;

    // 0 = distinto cada partida; otro número = siempre la misma ciudad (útil para probar)
    UPROPERTY(EditAnywhere, Category="Aleatorio") int32 Semilla = 0;

    UPROPERTY(EditAnywhere, Category="Aleatorio|Edificios") bool bAlturasAleatorias = true;
    UPROPERTY(EditAnywhere, Category="Aleatorio|Edificios") float AlturaMin = 3.f;   // metros
    UPROPERTY(EditAnywhere, Category="Aleatorio|Edificios") float AlturaMax = 25.f;

    UPROPERTY(EditAnywhere, Category="Aleatorio|Orbe") bool bOrbeAleatorio = true;
    UPROPERTY(EditAnywhere, Category="Aleatorio|Orbe") float AlturaOrbeMin = 28.f;
    UPROPERTY(EditAnywhere, Category="Aleatorio|Orbe") float AlturaOrbeMax = 40.f;
    // No poner el orbe a menos de esta distancia de la salida del jugador
    UPROPERTY(EditAnywhere, Category="Aleatorio|Orbe") float DistanciaMinOrbe = 4000.f; // cm

    UPROPERTY(EditAnywhere, Category="Aleatorio|NPC") bool bNPCsAleatorios = true;
    UPROPERTY(EditAnywhere, Category="Aleatorio|NPC") float TamCuadra = 1500.f;  // cm, igual que la ciudad
    // Zona libre alrededor de la salida del jugador al empezar
    UPROPERTY(EditAnywhere, Category="Aleatorio|NPC") float ZonaSegura = 1500.f; // cm

    // Por si quieres volver a barajar en mitad de la partida (Blueprint o consola)
    UFUNCTION(BlueprintCallable, Category="Aleatorio") void Barajar();

private:
    FRandomStream Azar;
    FVector Salida = FVector::ZeroVector;

    void BarajarEdificios(const TArray<AEdificio*>& Edificios);
    void BarajarOrbe(const TArray<AEdificio*>& Edificios);
    void BarajarNPCs(const TArray<AEdificio*>& Edificios);
};
