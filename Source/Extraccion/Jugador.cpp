// Jugador.cpp
#include "Jugador.h"
#include "Edificio.h"
#include "NPC.h"
#include "ModoCiudad.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/OverlapResult.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"
#include "Combate.h"
#include "TimerManager.h"
#include "InputCoreTypes.h"
#include "GameFramework/CharacterMovementComponent.h"

AJugador::AJugador()
{
    PrimaryActorTick.bCanEverTick = true;

    // Controles por defecto: el Blueprint hijo los hereda sin configurar nada
    static ConstructorHelpers::FObjectFinder<UInputAction> Saltar(TEXT("/Game/Input/Actions/IA_Jump.IA_Jump"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Mover(TEXT("/Game/Input/Actions/IA_Move.IA_Move"));
    static ConstructorHelpers::FObjectFinder<UInputAction> Mirar(TEXT("/Game/Input/Actions/IA_Look.IA_Look"));
    static ConstructorHelpers::FObjectFinder<UInputAction> MirarRaton(TEXT("/Game/Input/Actions/IA_MouseLook.IA_MouseLook"));
    static ConstructorHelpers::FObjectFinder<UInputAction> IAEscalar(TEXT("/Game/Ciudad/IA_Escalar.IA_Escalar"));
    static ConstructorHelpers::FObjectFinder<UInputAction> IAGolpear(TEXT("/Game/Ciudad/IA_Golpear.IA_Golpear"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCDefault(TEXT("/Game/Input/IMC_Default.IMC_Default"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCRaton(TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> IMCCiudad(TEXT("/Game/Ciudad/IMC_Ciudad.IMC_Ciudad"));

    JumpAction      = Saltar.Object;
    MoveAction      = Mover.Object;
    LookAction      = Mirar.Object;
    MouseLookAction = MirarRaton.Object;
    EscalarAction   = IAEscalar.Object;
    GolpearAction   = IAGolpear.Object;
    ContextoCiudad  = IMCCiudad.Object;
    if (IMCDefault.Succeeded()) ContextosBase.Add(IMCDefault.Object);
    if (IMCRaton.Succeeded())   ContextosBase.Add(IMCRaton.Object);

    // Combate: 3 puñetazos en cadena y una reacción al recibir golpe
    AnimacionesGolpe.Add(Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01")));
    AnimacionesGolpe.Add(Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02")));
    AnimacionesGolpe.Add(Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_03.MM_Attack_03")));
    AnimacionesGolpe.RemoveAll([](UAnimSequenceBase* A) { return A == nullptr; });
    AnimacionDolor = Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_02.MM_HitReact_Front_Lgt_02"));
}

void AJugador::NotifyControllerChanged()
{
    Super::NotifyControllerChanged();
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
    {
        for (UInputMappingContext* C : ContextosBase) if (C) Sub->AddMappingContext(C, 0);
        if (ContextoCiudad) Sub->AddMappingContext(ContextoCiudad, 10);
        PrepararCorrer();
        if (ContextoCorrer) Sub->AddMappingContext(ContextoCorrer, 10); // gana al clic del modo combate
    }
}

void AJugador::BeginPlay()
{
    VelocidadAndar = GetCharacterMovement()->MaxWalkSpeed;
    Estamina = EstaminaMax;
    Super::BeginPlay();
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
}

void AJugador::SetupPlayerInputComponent(UInputComponent* PIC)
{
    Super::SetupPlayerInputComponent(PIC); // mantiene mover, mirar y saltar
    if (auto* EIC = Cast<UEnhancedInputComponent>(PIC))
    {
        EIC->BindAction(EscalarAction, ETriggerEvent::Triggered, this, &AJugador::Escalar);
        EIC->BindAction(GolpearAction, ETriggerEvent::Started,   this, &AJugador::Golpear);
        PrepararCorrer();
        EIC->BindAction(CorrerAction, ETriggerEvent::Started,   this, &AJugador::EmpezarCorrer);
        EIC->BindAction(CorrerAction, ETriggerEvent::Completed, this, &AJugador::DejarCorrer);
    }
}

void AJugador::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    EsperaReporte -= DeltaTime;
    EsperaGolpe -= DeltaTime;

    ActualizarEstamina(DeltaTime);

    // Regeneración: 3 s sin daño y la vida sube poco a poco
    TiempoSinDanio += DeltaTime;
    if (Vida > 0.f && Vida < VidaMax && TiempoSinDanio >= EsperaRegeneracion)
        Vida = FMath::Min(Vida + RegeneracionPorSegundo * DeltaTime, VidaMax);

    // ¿Qué edificio tengo a la vista? Rayo desde el centro de la cámara
    EdificioApuntado = nullptr;
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    FVector Ojo; FRotator Rot;
    PC->GetPlayerViewPoint(Ojo, Rot);
    FHitResult Hit;
    FCollisionQueryParams P; P.AddIgnoredActor(this);
    if (GetWorld()->LineTraceSingleByChannel(Hit, Ojo, Ojo + Rot.Vector() * AlcanceVista, ECC_Visibility, P))
        EdificioApuntado = Cast<AEdificio>(Hit.GetActor());
}

void AJugador::Escalar(const FInputActionValue& Valor)
{
    if (!EdificioApuntado) return;
    if (bAgotado || Estamina <= 0.f) return; // sin estamina no se puede escalar

    const float DT = GetWorld()->GetDeltaSeconds();
    const float Antes = EdificioApuntado->AlturaObjetivo;
    EdificioApuntado->CambiarAltura(Valor.Get<float>() * VelocidadEscala * DT);

    // Solo cuesta si el edificio cambió de verdad (no en el tope de 0,5 m o 40 m)
    if (!FMath::IsNearlyEqual(Antes, EdificioApuntado->AlturaObjetivo))
    {
        GastarEstamina(GastoEscalarPorSegundo * DT);
        if (EsperaReporte <= 0.f) { Reportar(); EsperaReporte = 1.f; } // 1 reporte por segundo
    }
}

void AJugador::Golpear()
{
    if (EsperaGolpe > 0.f || Vida <= 0.f) return;
    EsperaGolpe = TiempoEntreGolpes;

    // Golpe en la dirección de la cámara, como en un juego de acción
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
        SetActorRotation(FRotator(0, PC->GetControlRotation().Yaw, 0));

    // Cadena de puñetazos 1-2-3
    if (AnimacionesGolpe.Num() > 0)
    {
        Combate::Reproducir(this, AnimacionesGolpe[IndiceCombo % AnimacionesGolpe.Num()], 1.2f);
        ++IndiceCombo;
    }

    GetWorldTimerManager().SetTimer(TimerImpacto, this, &AJugador::AplicarGolpe, RetrasoImpacto, false);
    Reportar(); // los testigos lo ven al lanzar el golpe
}

void AJugador::AplicarGolpe()
{
    TArray<FOverlapResult> Resultados;
    FCollisionQueryParams P; P.AddIgnoredActor(this);
    const FVector Centro = GetActorLocation() + GetActorForwardVector() * 100.f;
    GetWorld()->OverlapMultiByObjectType(Resultados, Centro, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(120.f), P);

    TSet<ANPC*> Golpeados;
    for (const FOverlapResult& R : Resultados)
        if (ANPC* N = Cast<ANPC>(R.GetActor())) Golpeados.Add(N);
    for (ANPC* N : Golpeados)
        UGameplayStatics::ApplyDamage(N, DanioGolpe, GetController(), this, nullptr);
}

void AJugador::Reportar()
{
    if (AModoCiudad* Modo = GetWorld()->GetAuthGameMode<AModoCiudad>()) Modo->ReportarAccion(this);
}

float AJugador::TakeDamage(float Danio, FDamageEvent const& Evento, AController* Inst, AActor* Causante)
{
    if (Vida <= 0.f) return 0.f;
    Super::TakeDamage(Danio, Evento, Inst, Causante);
    Vida = FMath::Max(Vida - Danio, 0.f);
    TiempoSinDanio = 0.f;

    if (Vida <= 0.f)
    {
        GetWorldTimerManager().ClearTimer(TimerImpacto);
        Combate::Ragdoll(this);
        if (APlayerController* PC = Cast<APlayerController>(GetController())) DisableInput(PC);
        if (AModoCiudad* Modo = GetWorld()->GetAuthGameMode<AModoCiudad>()) Modo->Perder();
        return Danio;
    }
    
    Combate::Reproducir(this, AnimacionDolor);
    if (Causante) // empujón hacia atrás
        LaunchCharacter((GetActorLocation() - Causante->GetActorLocation()).GetSafeNormal2D() * 300.f + FVector(0, 0, 100), true, false);
    return Danio;
}

bool AJugador::EstaVivo()
{
    return Vida > 0;
}

// ---------------------------------------------------------------- Estamina

void AJugador::PrepararCorrer()
{
    // Si no hay acción asignada, la creamos en memoria con Shift izquierdo (no hace falta ningún asset)
    if (!CorrerAction)
    {
        CorrerAction = NewObject<UInputAction>(this, TEXT("IA_Correr"));
        CorrerAction->ValueType = EInputActionValueType::Boolean;
    }
    if (!ContextoCorrer)
    {
        ContextoCorrer = NewObject<UInputMappingContext>(this, TEXT("IMC_Correr"));
        ContextoCorrer->MapKey(CorrerAction, EKeys::LeftShift);
    }
}

void AJugador::GastarEstamina(float Cantidad)
{
    Estamina = FMath::Max(Estamina - Cantidad, 0.f);
    TiempoSinGastar = 0.f;
    if (Estamina <= 0.f) bAgotado = true;
}

void AJugador::ActualizarEstamina(float DeltaTime)
{
    UCharacterMovementComponent* Mov = GetCharacterMovement();
    const bool bMoviendose = GetVelocity().Size2D() > 10.f;

    // Se corre solo con Shift, moviéndose, en el suelo y sin estar agotado
    bCorriendo = bQuiereCorrer && bMoviendose && Mov->IsMovingOnGround() && !bAgotado && Vida > 0.f;
    Mov->MaxWalkSpeed = bCorriendo ? VelocidadCorrer : VelocidadAndar;

    if (bCorriendo)
    {
        GastarEstamina(GastoCorrerPorSegundo * DeltaTime);
        return;
    }

    // Recuperación tras un momento sin gastar (no en el aire)
    TiempoSinGastar += DeltaTime;
    if (TiempoSinGastar >= EsperaRecuperarEstamina && !Mov->IsFalling())
        Estamina = FMath::Min(Estamina + RecuperacionPorSegundo * DeltaTime, EstaminaMax);

    if (bAgotado && Estamina >= EstaminaMax * UmbralAgotado) bAgotado = false;
}

void AJugador::Jump()
{
    // Solo cuesta si de verdad va a saltar (en el suelo)
    if (!CanJump()) return;
    if (bAgotado || Estamina < CosteSalto) return; // sin fuerzas para saltar
    GastarEstamina(CosteSalto);
    Super::Jump();
}
