// InicializadorMundo.cpp
#include "InicializadorMundo.h"
#include "Edificio.h"
#include "Orbe.h"
#include "NPC.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Components/BillboardComponent.h"

AInicializadorMundo::AInicializadorMundo()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz"));
#if WITH_EDITORONLY_DATA
    CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icono"))->SetupAttachment(RootComponent);
#endif
}

void AInicializadorMundo::BeginPlay()
{
    Super::BeginPlay();
    Barajar();
}

void AInicializadorMundo::Barajar()
{
    if (Semilla != 0) Azar.Initialize(Semilla);
    else              Azar.GenerateNewSeed();
    UE_LOG(LogTemp, Log, TEXT("InicializadorMundo: semilla %d"), Azar.GetCurrentSeed());

    // Salida del jugador (para no poner el orbe ni NPC encima)
    for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It) { Salida = It->GetActorLocation(); break; }

    TArray<AEdificio*> Edificios;
    for (TActorIterator<AEdificio> It(GetWorld()); It; ++It) Edificios.Add(*It);
    if (Edificios.Num() == 0) return;

    if (bAlturasAleatorias) BarajarEdificios(Edificios);
    if (bOrbeAleatorio)     BarajarOrbe(Edificios);
    if (bNPCsAleatorios)    BarajarNPCs(Edificios);
}

void AInicializadorMundo::BarajarEdificios(const TArray<AEdificio*>& Edificios)
{
    for (AEdificio* E : Edificios)
    {
        E->ObjetoEncima = nullptr;
        E->FijarAltura(Azar.FRandRange(AlturaMin, AlturaMax));
    }
}

void AInicializadorMundo::BarajarOrbe(const TArray<AEdificio*>& Edificios)
{
    AOrbe* Orbe = nullptr;
    for (TActorIterator<AOrbe> It(GetWorld()); It; ++It) { Orbe = *It; break; }
    if (!Orbe) return;

    // Candidatos: edificios lejos de la salida (si no hay ninguno, vale cualquiera)
    TArray<AEdificio*> Lejos;
    for (AEdificio* E : Edificios)
        if (FVector::Dist2D(E->GetActorLocation(), Salida) >= DistanciaMinOrbe) Lejos.Add(E);
    const TArray<AEdificio*>& Lista = Lejos.Num() > 0 ? Lejos : Edificios;

    for (AEdificio* E : Edificios) if (E->ObjetoEncima == Orbe) E->ObjetoEncima = nullptr;

    AEdificio* Elegido = Lista[Azar.RandRange(0, Lista.Num() - 1)];
    Elegido->FijarAltura(Azar.FRandRange(AlturaOrbeMin, AlturaOrbeMax));
    Elegido->ObjetoEncima = Orbe;
    Orbe->SetActorLocation(Elegido->GetTecho() + FVector(0, 0, 100));
}

void AInicializadorMundo::BarajarNPCs(const TArray<AEdificio*>& Edificios)
{
    static const FVector2D Lados[4] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };

    for (TActorIterator<ANPC> It(GetWorld()); It; ++It)
    {
        ANPC* N = *It;
        FVector Punto;
        for (int32 Intento = 0; Intento < 10; ++Intento)
        {
            // Centro de una calle junto a un edificio al azar, con un desvío a lo largo de la calle
            const FVector Base = Edificios[Azar.RandRange(0, Edificios.Num() - 1)]->GetActorLocation();
            const FVector2D L = Lados[Azar.RandRange(0, 3)];
            const float Desvio = Azar.FRandRange(-TamCuadra * 0.3f, TamCuadra * 0.3f);
            Punto = Base + FVector(L.X * TamCuadra * 0.5f + L.Y * Desvio,
                                   L.Y * TamCuadra * 0.5f + L.X * Desvio, 100.f);
            if (FVector::Dist2D(Punto, Salida) >= ZonaSegura) break;
        }
        N->SetActorLocationAndRotation(Punto, FRotator(0, Azar.FRandRange(0.f, 360.f), 0),
                                       false, nullptr, ETeleportType::TeleportPhysics);
    }
}
