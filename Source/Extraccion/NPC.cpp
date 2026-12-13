// NPC.cpp
#include "NPC.h"
#include "Combate.h"
#include "AIController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ANPC::ANPC()
{
    PrimaryActorTick.bCanEverTick = true;
    AIControllerClass = AAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    bUseControllerRotationYaw = false;

    UCharacterMovementComponent* Mov = GetCharacterMovement();
    Mov->bOrientRotationToMovement = true;
    Mov->RotationRate = FRotator(0, 500, 0);
    Mov->MaxWalkSpeed = 200.f;
    Mov->GetNavMovementProperties()->bUseAccelerationForPaths = true; // sin esto el Anim BP cree que está quieto

    // Apariencia: maniquí con el Anim BP de combate (tiene el slot DefaultSlot)
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
    USkeletalMeshComponent* Malla = GetMesh();
    Malla->SetRelativeLocationAndRotation(FVector(0, 0, -96), FRotator(0, -90, 0));
    if (USkeletalMesh* SKM = Combate::Cargar<USkeletalMesh>(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")))
        Malla->SetSkeletalMeshAsset(SKM);
    static ConstructorHelpers::FClassFinder<UAnimInstance> ABP(TEXT("/Game/Variant_Combat/Anims/ABP_Manny_Combat"));
    if (ABP.Succeeded()) Malla->SetAnimInstanceClass(ABP.Class);

    AnimacionesGolpe.Add(Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01")));
    AnimacionesGolpe.Add(Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_02.MM_Attack_02")));
    AnimacionesGolpe.RemoveAll([](UAnimSequenceBase* A) { return A == nullptr; });
    AnimacionDolor = Combate::Cargar<UAnimSequenceBase>(TEXT("/Game/Characters/Mannequins/Anims/Rifle/HitReact/MM_HitReact_Front_Lgt_01.MM_HitReact_Front_Lgt_01"));
}

void ANPC::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bMuerto) return;
    Temporizador -= DeltaTime;
    EsperaAtaque -= DeltaTime;
    if (bLoco) { Perseguir(DeltaTime); return; }
    if (Temporizador <= 0.f) { Pasear(); Temporizador = FMath::FRandRange(3.f, 6.f); }
}

void ANPC::Pasear()
{
    AAIController* IA = Cast<AAIController>(GetController());
    if (!IA) return;
    // Punto al azar a 15 m; el AIController lo proyecta sobre el NavMesh
    const FVector2D Azar = FVector2D(FMath::VRand()).GetSafeNormal() * FMath::FRandRange(300.f, 1500.f);
    const FVector Destino = GetActorLocation() + FVector(Azar.X, Azar.Y, 0.f);
    IA->MoveToLocation(Destino, 50.f, true, true, /*bProjectDestinationToNavigation*/ true);
}

void ANPC::Perseguir(float DeltaTime)
{
    APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0);
    AAIController* IA = Cast<AAIController>(GetController());
    if (!Jugador || !IA) return;

    if (Temporizador <= 0.f) { IA->MoveToActor(Jugador, AlcanceAtaque * 0.6f); Temporizador = 0.5f; }

    if (EsperaAtaque <= 0.f && GetDistanceTo(Jugador) < AlcanceAtaque)
    {
        Atacar(Jugador);
        EsperaAtaque = TiempoEntreGolpes;
    }
}

void ANPC::Atacar(APawn* Jugador)
{
    // Mirar al jugador y lanzar el golpe
    FRotator Mirar = (Jugador->GetActorLocation() - GetActorLocation()).Rotation();
    SetActorRotation(FRotator(0, Mirar.Yaw, 0));
    Combate::Reproducir(this, Combate::AlAzar(AnimacionesGolpe));

    // El daño llega cuando el puño toca, y solo si el jugador sigue cerca
    TWeakObjectPtr<APawn> Objetivo = Jugador;
    GetWorldTimerManager().SetTimer(TimerImpacto, FTimerDelegate::CreateWeakLambda(this, [this, Objetivo]()
    {
        if (bMuerto || !Objetivo.IsValid()) return;
        if (GetDistanceTo(Objetivo.Get()) < AlcanceAtaque * 1.2f)
            UGameplayStatics::ApplyDamage(Objetivo.Get(), DanioAtaque, GetController(), this, nullptr);
    }), RetrasoImpacto, false);
}

bool ANPC::PuedeVer(AActor* Objetivo) const
{
    if (!Objetivo || bMuerto) return false;
    const FVector Ojos = GetActorLocation() + FVector(0, 0, 60);
    FVector Dir = Objetivo->GetActorLocation() - Ojos;
    const float Dist = Dir.Size();
    if (Dist > DistanciaVision) return false;                                      // 1) distancia
    Dir /= Dist;
    const float CosCono = FMath::Cos(FMath::DegreesToRadians(AnguloVision));
    if (FVector::DotProduct(GetActorForwardVector(), Dir) < CosCono) return false; // 2) cono
    FHitResult Hit;
    FCollisionQueryParams P; P.AddIgnoredActor(this); P.AddIgnoredActor(Objetivo);
    return !GetWorld()->LineTraceSingleByChannel(Hit, Ojos, Objetivo->GetActorLocation(),
                                                  ECC_Visibility, P);              // 3) línea de vista
}

void ANPC::Enloquecer()
{
    if (bLoco || bMuerto) return;
    bLoco = true;
    Temporizador = 0.f;
    GetCharacterMovement()->MaxWalkSpeed = VelocidadLocoMin; // el modo de juego la sube con el caos
    AlEnloquecer();
}

void ANPC::ActualizarVelocidad(float Caos01)
{
    if (!bLoco || bMuerto) return;
    GetCharacterMovement()->MaxWalkSpeed = FMath::Lerp(VelocidadLocoMin, VelocidadLocoMax, FMath::Clamp(Caos01, 0.f, 1.f));
}

float ANPC::TakeDamage(float Danio, FDamageEvent const& Evento, AController* Inst, AActor* Causante)
{
    if (bMuerto) return 0.f;
    Super::TakeDamage(Danio, Evento, Inst, Causante);
    Vida -= Danio;
    Enloquecer();
    if (Vida <= 0.f) { Morir(); return Danio; }

    Combate::Reproducir(this, AnimacionDolor);
    EsperaAtaque = FMath::Max(EsperaAtaque, 0.6f);         // aturdido un momento
    if (Causante)                                          // empujón hacia atrás
        LaunchCharacter((GetActorLocation() - Causante->GetActorLocation()).GetSafeNormal2D() * 400.f + FVector(0, 0, 150), true, true);
    return Danio;
}

void ANPC::Morir()
{
    bMuerto = true;
    GetWorldTimerManager().ClearTimer(TimerImpacto);
    if (AAIController* IA = Cast<AAIController>(GetController())) IA->StopMovement();
    DetachFromControllerPendingDestroy();
    Combate::Ragdoll(this);
    SetLifeSpan(8.f);
}
