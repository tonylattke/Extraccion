// Orbe.cpp
#include "Orbe.h"
#include "Components/SphereComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Jugador.h"
#include "ModoCiudad.h"

AOrbe::AOrbe()
{
    PrimaryActorTick.bCanEverTick = true;
    Esfera = CreateDefaultSubobject<USphereComponent>(TEXT("Esfera"));
    Esfera->SetSphereRadius(80.f);
    Esfera->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    RootComponent = Esfera;

    Malla = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
    Malla->SetupAttachment(Esfera);
    Malla->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Bola(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Bola.Succeeded()) Malla->SetStaticMesh(Bola.Object);
}

void AOrbe::BeginPlay()
{
    Super::BeginPlay();
    Esfera->OnComponentBeginOverlap.AddDynamic(this, &AOrbe::AlTocar);
}

void AOrbe::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    AddActorLocalRotation(FRotator(0, 90.f * DeltaTime, 0)); // gira para que se note
}

void AOrbe::AlTocar(UPrimitiveComponent*, AActor* Otro, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
    if (!Cast<AJugador>(Otro)) return;
    if (AModoCiudad* Modo = GetWorld()->GetAuthGameMode<AModoCiudad>()) Modo->Ganar();
    Destroy();
}