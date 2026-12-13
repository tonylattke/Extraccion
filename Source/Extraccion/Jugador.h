// Jugador.h
#pragma once
#include "CoreMinimal.h"
#include "ExtraccionCharacter.h"
#include "InputActionValue.h"
#include "Engine/TimerHandle.h"
#include "Jugador.generated.h"

class AEdificio; class UAnimSequenceBase; class UInputAction; class UInputMappingContext;

UCLASS()
class EXTRACCION_API AJugador : public AExtraccionCharacter
{
    GENERATED_BODY()
public:
    AJugador();
    virtual void BeginPlay() override;
    virtual void NotifyControllerChanged() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PIC) override;
    virtual void Jump() override; // saltar gasta estamina
    virtual float TakeDamage(float Danio, struct FDamageEvent const& Evento,
                             AController* Instigador, AActor* Causante) override;

    UPROPERTY(EditAnywhere, Category="Input") UInputAction* EscalarAction;
    UPROPERTY(EditAnywhere, Category="Input") UInputAction* GolpearAction;
    UPROPERTY(EditAnywhere, Category="Input") UInputMappingContext* ContextoCiudad;
    // Mover/mirar/saltar: se añaden aquí para no depender del PlayerController
    UPROPERTY(EditAnywhere, Category="Input") TArray<UInputMappingContext*> ContextosBase;
    UPROPERTY(EditAnywhere, Category="Ciudad") float AlcanceVista = 6000.f;   // cm
    UPROPERTY(EditAnywhere, Category="Ciudad") float VelocidadEscala = 8.f;   // m/s

    UPROPERTY(EditAnywhere, Category="Combate") float DanioGolpe = 10.f;
    UPROPERTY(EditAnywhere, Category="Combate") float TiempoEntreGolpes = 0.6f;  // s
    UPROPERTY(EditAnywhere, Category="Combate") float RetrasoImpacto = 0.25f;    // s, cuando el puño llega
    UPROPERTY(EditAnywhere, Category="Combate") TArray<UAnimSequenceBase*> AnimacionesGolpe;
    UPROPERTY(EditAnywhere, Category="Combate") UAnimSequenceBase* AnimacionDolor = nullptr;

    UPROPERTY(EditAnywhere, Category="Vida") float VidaMax = 100.f;
    // Tras este tiempo sin recibir daño, la vida se recupera sola
    UPROPERTY(EditAnywhere, Category="Vida") float EsperaRegeneracion = 3.f;    // s
    UPROPERTY(EditAnywhere, Category="Vida") float RegeneracionPorSegundo = 10.f;

    // ---- Estamina: correr (Shift) y saltar la gastan
    UPROPERTY(EditAnywhere, Category="Estamina") float EstaminaMax = 100.f;
    UPROPERTY(EditAnywhere, Category="Estamina") float VelocidadCorrer = 750.f;        // cm/s
    UPROPERTY(EditAnywhere, Category="Estamina") float GastoCorrerPorSegundo = 20.f;   // 5 s corriendo
    UPROPERTY(EditAnywhere, Category="Estamina") float CosteSalto = 25.f;              // 4 saltos seguidos
    UPROPERTY(EditAnywhere, Category="Estamina") float GastoEscalarPorSegundo = 15.f;  // mientras Q/E cambia un edificio
    UPROPERTY(EditAnywhere, Category="Estamina") float EsperaRecuperarEstamina = 1.f;  // s sin gastar
    UPROPERTY(EditAnywhere, Category="Estamina") float RecuperacionPorSegundo = 15.f;
    // Al vaciarse, no se puede correr ni saltar hasta recuperar este porcentaje
    UPROPERTY(EditAnywhere, Category="Estamina") float UmbralAgotado = 0.3f;
    // Opcional: si lo dejas vacío, se crea una acción con Shift izquierdo al jugar
    UPROPERTY(EditAnywhere, Category="Input") UInputAction* CorrerAction = nullptr;

    UPROPERTY(BlueprintReadOnly, Category="Estamina") float Estamina = 100.f;
    UPROPERTY(BlueprintReadOnly, Category="Estamina") bool bCorriendo = false;
    UPROPERTY(BlueprintReadOnly, Category="Estamina") bool bAgotado = false;

    // Para las barras del HUD (0 a 1)
    UFUNCTION(BlueprintPure, Category="HUD") float GetPorcentajeEstamina() const { return EstaminaMax > 0.f ? Estamina / EstaminaMax : 0.f; }
    UFUNCTION(BlueprintPure, Category="HUD") float GetPorcentajeVida() const { return VidaMax > 0.f ? Vida / VidaMax : 0.f; }

    UPROPERTY(BlueprintReadOnly) float Vida = 100.f;
    UPROPERTY(BlueprintReadOnly) AEdificio* EdificioApuntado = nullptr;
    
    UFUNCTION(BlueprintCallable) bool EstaVivo();

private:
    void Escalar(const FInputActionValue& Valor);
    void Golpear();
    void Reportar();
    void AplicarGolpe();
    float EsperaReporte = 0.f;
    float EsperaGolpe = 0.f;
    float TiempoSinDanio = 0.f;
    float TiempoSinGastar = 0.f;
    float VelocidadAndar = 500.f;
    bool bQuiereCorrer = false;
    UPROPERTY() UInputMappingContext* ContextoCorrer = nullptr;
    void PrepararCorrer();
    void EmpezarCorrer() { bQuiereCorrer = true; }
    void DejarCorrer()   { bQuiereCorrer = false; }
    void ActualizarEstamina(float DeltaTime);
    void GastarEstamina(float Cantidad);
    int32 IndiceCombo = 0;
    FTimerHandle TimerImpacto;
};