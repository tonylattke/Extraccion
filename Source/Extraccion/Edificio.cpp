// Edificio.cpp
#include "Edificio.h"
#include "UObject/ConstructorHelpers.h"

AEdificio::AEdificio()
{
    PrimaryActorTick.bCanEverTick = true;
    Raiz   = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
    Pivote = CreateDefaultSubobject<USceneComponent>(TEXT("Pivote"));
    Malla  = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Malla"));
    RootComponent = Raiz;
    Pivote->SetupAttachment(Raiz);
    Malla->SetupAttachment(Pivote);
    Malla->SetRelativeLocation(FVector(0, 0, 50)); // cubo de 1 m con la base en Z = 0

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cubo(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cubo.Succeeded()) 
        Malla->SetStaticMesh(Cubo.Object);
}

void AEdificio::OnConstruction(const FTransform& T) 
{ 
    FijarAltura(AlturaObjetivo); 
}

void AEdificio::FijarAltura(float Metros)
{
    AlturaObjetivo = AlturaActual = FMath::Clamp(Metros, AlturaMin, AlturaMax);
    Pivote->SetRelativeScale3D(FVector(Ancho, Ancho, AlturaActual)); // 1 unidad de escala = 1 m
}

void AEdificio::CambiarAltura(float DeltaMetros)
{
    AlturaObjetivo = FMath::Clamp(AlturaObjetivo + DeltaMetros, AlturaMin, AlturaMax);
}

FVector AEdificio::GetTecho() const
{
    return GetActorLocation() + FVector(0, 0, AlturaActual * 100.f);
}

void AEdificio::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (FMath::IsNearlyEqual(AlturaActual, AlturaObjetivo)) 
        return;

    AlturaActual = FMath::FInterpConstantTo(AlturaActual, AlturaObjetivo, DeltaTime, Velocidad);
    Pivote->SetRelativeScale3D(FVector(Ancho, Ancho, AlturaActual));
    
    if (ObjetoEncima) 
        ObjetoEncima->SetActorLocation(GetTecho() + FVector(0, 0, 100));
}