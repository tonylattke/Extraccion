// ModoCiudad.cpp
#include "ModoCiudad.h"
#include "Edificio.h"
#include "Orbe.h"
#include "NPC.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "InicializadorMundo.h"

AModoCiudad::AModoCiudad()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AModoCiudad::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bTerminado || Caos <= 0.f) return;
    EsperaRefuerzos -= DeltaTime;
    if (EsperaRefuerzos > 0.f) return;
    EsperaRefuerzos = IntervaloRefuerzos;
    LlamarRefuerzos();
}

void AModoCiudad::LlamarRefuerzos()
{
    APawn* Jugador = UGameplayStatics::GetPlayerPawn(this, 0);
    if (!Jugador) return;
    const float Caos01 = Caos / 100.f;

    // Contar vivos y locos, y subir la velocidad de los que ya persiguen
    int32 Vivos = 0, Locos = 0;
    TArray<ANPC*> Tranquilos;
    for (ANPC* N : NPCs)
    {
        if (!IsValid(N) || N->bMuerto) continue;
        ++Vivos;
        if (N->bLoco) { ++Locos; N->ActualizarVelocidad(Caos01); }
        else Tranquilos.Add(N);
    }

    // ¿Cuántos deberían perseguirte con este caos?
    const int32 Deseados = FMath::CeilToInt(Vivos * FraccionPerseguidoresMax * Caos01);
    int32 Faltan = FMath::Min(Deseados - Locos, RefuerzosPorRevision);
    if (Faltan <= 0 || Tranquilos.Num() == 0) return;

    // Vienen los más cercanos: "han oído el jaleo"
    const FVector Donde = Jugador->GetActorLocation();
    Tranquilos.Sort([&Donde](const ANPC& A, const ANPC& B)
    {
        return FVector::DistSquared(A.GetActorLocation(), Donde) < FVector::DistSquared(B.GetActorLocation(), Donde);
    });
    for (int32 i = 0; i < Faltan && i < Tranquilos.Num(); ++i)
    {
        Tranquilos[i]->Enloquecer();
        Tranquilos[i]->ActualizarVelocidad(Caos01);
    }
}

void AModoCiudad::BeginPlay()
{
    Super::BeginPlay();

    // Si el nivel ya trae la ciudad (creada con crear_ciudad.py), solo registra los NPC
    for (TActorIterator<ANPC> It(GetWorld()); It; ++It) NPCs.Add(*It);
    if (TActorIterator<AEdificio>(GetWorld()))
    {
        // Ciudad ya colocada: si nadie la baraja, se crea un inicializador que lo haga
        if (!TActorIterator<AInicializadorMundo>(GetWorld()))
            GetWorld()->SpawnActor<AInicializadorMundo>(AInicializadorMundo::StaticClass(), FTransform::Identity);
        return;
    }
    FActorSpawnParameters P;
    P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    // 1) Ciudad: un edificio por cuadra, centrada en el origen (el origen queda en un cruce)
    TArray<AEdificio*> Edificios;
    for (int32 X = 0; X < Cuadras; ++X)
    for (int32 Y = 0; Y < Cuadras; ++Y)
    {
        const FVector Lugar((X - Cuadras / 2.f + 0.5f) * TamCuadra,
                            (Y - Cuadras / 2.f + 0.5f) * TamCuadra, 0.f);
        AEdificio* E = GetWorld()->SpawnActor<AEdificio>(ClaseEdificio, Lugar, FRotator::ZeroRotator, P);
        if (!E) continue;
        E->FijarAltura(FMath::FRandRange(3.f, 25.f));
        Edificios.Add(E);
    }
    if (Edificios.Num() == 0) return;

    // 2) Orbe encima de un edificio al azar, que se vuelve muy alto
    AEdificio* Elegido = Edificios[FMath::RandRange(0, Edificios.Num() - 1)];
    Elegido->FijarAltura(FMath::FRandRange(28.f, 40.f));
    Elegido->ObjetoEncima = GetWorld()->SpawnActor<AOrbe>(ClaseOrbe,
        Elegido->GetTecho() + FVector(0, 0, 100), FRotator::ZeroRotator, P);

    // 3) NPC en las calles (a media cuadra de un edificio al azar)
    for (int32 i = 0; i < NumNPCs; ++i)
    {
        AEdificio* E = Edificios[FMath::RandRange(0, Edificios.Num() - 1)];
        const FVector Lugar = E->GetActorLocation() + FVector(TamCuadra / 2.f, 0, 100);
        if (ANPC* N = GetWorld()->SpawnActor<ANPC>(ClaseNPC, Lugar, FRotator::ZeroRotator, P))
            NPCs.Add(N);
    }
}

void AModoCiudad::ReportarAccion(AActor* Autor)
{
    if (bTerminado || !Autor) return;

    bool bAlguienVio = false;
    for (ANPC* N : NPCs)
        if (IsValid(N) && N->PuedeVer(Autor)) { N->Enloquecer(); bAlguienVio = true; }

    if (!bAlguienVio) return;  // nadie vio: no pasa nada

    Caos = FMath::Min(Caos + CaosPorAccion, 100.f);
    const float Radio = Caos * 50.f; // 100 de caos = 50 m de contagio
    for (ANPC* N : NPCs)
        if (IsValid(N) && N->GetDistanceTo(Autor) < Radio) N->Enloquecer();
}

void AModoCiudad::Ganar()  
{ 
    EstadoActual = 1;
    Terminar(TEXT("¡Encontraste el orbe!")); 
}

void AModoCiudad::Perder()
{ 
    EstadoActual = -1;
    Terminar(TEXT("Te atraparon...")); 
}

void AModoCiudad::Terminar(const FString& Texto)
{
    if (bTerminado) return;
    bTerminado = true;
    Mensaje = Texto;
    FTimerHandle T;
    GetWorldTimerManager().SetTimer(T, this, &AModoCiudad::Reiniciar, 4.f, false);
}

void AModoCiudad::Reiniciar()
{
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

