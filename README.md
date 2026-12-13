# Extracción — Ciudad Elástica

Juego en tercera persona hecho con **Unreal Engine 5.8** y C++. Recorres una ciudad de 10 × 10 cuadras, cambias la altura de los edificios para trepar y buscas el **orbe mágico** que está en el techo de uno de ellos. Si los peatones (NPC) te ven alterar la ciudad o golpear a alguien, se vuelven locos y te atacan.

## Cómo se juega

| Acción | Control |
| --- | --- |
| Moverse | W A S D |
| Acelerar | Shift + Moverse |
| Mirar | Ratón |
| Saltar | Espacio |
| Hacer crecer el edificio al que apuntas | E (mantener) |
| Encoger el edificio al que apuntas | Q (mantener) |
| Golpear (cadena de 3 puñetazos) | Clic izquierdo |

- **Objetivo:** tocar el orbe. Está en un edificio de 28 a 40 m, demasiado alto para saltar. Hay que encoger un edificio vecino, subirse, hacerlo crecer y saltar de techo en techo (o encoger el del orbe).
- **Escalar:** apunta con el centro de la cámara a un edificio (alcance 60 m). Su altura va de 0,5 m a 40 m y solo cambia en vertical.
- **Testigos:** cada vez que escalas o golpeas, cada NPC comprueba si te ve: menos de 25 m, dentro de su cono de visión de 120° y sin nada en medio. **Si nadie te ve, no pasa nada.**
- **Caos (0–100):** cada acción vista suma 10. Los testigos enloquecen, y la locura se contagia a los NPC cercanos (radio = caos × 0,5 m).
- **NPC loco:** corre hacia ti y te golpea cada 1,5 s (10 de daño). No puede subir a los techos: subir es tu escape.
- **Combate:** tus puñetazos hacen 10 de daño; un NPC aguanta 3. Los golpes empujan y hacen reaccionar al que los recibe; al morir, cae como muñeco de trapo.
- **Fin:** ganas al tocar el orbe; pierdes si tu vida llega a 0. El nivel se reinicia a los 4 s.
- **Estamina:** el escalar edificios, correr y saltar consumen estamina.
- **Cada partida es distinta:** al empezar se barajan las alturas de los edificios, el edificio del orbe y la posición de los NPC.

## Requisitos

- Unreal Engine 5.8 (ruta usada por `build.bat`: `F:\Programs\UnrealEngine\UE_5.8`).
- Visual Studio 2022 con la carga de trabajo de C++ para juegos.
- Plugins (ya activados en `Extraccion.uproject`): Python Editor Script Plugin y Editor Scripting Utilities.

## Compilar

1. Cierra el editor.
2. Ejecuta `build.bat` en la raíz del repositorio. Compila `ExtraccionEditor` (Win64, Development) y muestra `=== BUILD OK ===` o el código de error.
3. Si añadiste archivos o cambiaste `Extraccion.Build.cs`: clic derecho en `Extraccion.uproject` → *Generate Visual Studio project files*, y compila otra vez.

## Crear o regenerar la ciudad

El nivel de juego es `/Game/Level/L_Ciudad`. Para (re)construirlo:

1. Abre el editor.
2. En el **Output Log**, cambia `Cmd` a `Python` y escribe:

   ```python
   import crear_ciudad; crear_ciudad.main()
   ```

3. Pulsa **P** en el viewport: el NavMesh debe verse en verde. Si no, borra el actor `NavMesh` y coloca a mano un *Nav Mesh Bounds Volume* que cubra la ciudad.
4. Dale a **Play**.

El script (`Content/Python/crear_ciudad.py`) borra lo que creó en ejecuciones anteriores (actores con la etiqueta `CiudadGen`) y coloca:

- suelo, sol y cielo (si el nivel no tiene luz) y el volumen del NavMesh;
- 100 edificios (`AEdificio`) y el orbe (`AOrbe`);
- `Salida_Jugador` (PlayerStart) en el cruce (0, 0);
- 30 NPC (`ANPC`) y el `InicializadorMundo`;
- en `/Game/Ciudad`: `IA_Escalar`, `IA_Golpear`, `IMC_Ciudad` y `BP_ModoCiudad`, que pone como modo de juego del nivel y que hace aparecer `/Game/Characters/BP_Jugador`.

Ajustes al principio del script: número de cuadras, tamaño de cuadra, rangos de altura, número de NPC y semilla.

## Ajustar el juego sin tocar código

Todos estos valores se editan en el panel **Details** o en los *Class Defaults*:

| Dónde | Categoría | Qué ajusta |
| --- | --- | --- |
| `InicializadorMundo` (en el nivel) | Aleatorio | Semilla (0 = distinta cada vez), rangos de altura, altura del orbe, distancia mínima del orbe a la salida, zona segura sin NPC |
| `BP_Jugador` | Combate, Ciudad, Input | Daño, ritmo y animaciones de golpe; alcance de la vista; velocidad de escalado; acciones y contextos de input; clase del HUD |
| `ANPC` | NPC, Combate | Distancia y ángulo de visión, vida, daño, alcance y ritmo de ataque, animaciones |
| `BP_ModoCiudad` | Ciudad | Caos por acción y clases usadas al generar la ciudad sin script |
| `AEdificio` | Edificio | Altura mínima y máxima, ancho, velocidad de cambio |

## Estructura del repositorio

```
Extraccion/
├─ build.bat                      Compila el editor
├─ Extraccion.uproject
├─ Content/
│  ├─ Level/L_Ciudad.umap         Nivel del juego
│  ├─ Ciudad/                     Inputs y BP_ModoCiudad (creados por el script)
│  ├─ Characters/BP_Jugador       Blueprint del jugador (hijo de AJugador)
│  └─ Python/crear_ciudad.py      Generador de la ciudad
└─ Source/Extraccion/             Código C++ del juego (ver INFORME.md)
```

## Problemas conocidos

- **HUD:** la clase `UHUDCiudad` existe, pero falta crear el Widget Blueprint `WBP_HUD` (hijo de `HUDCiudad`, con `BarraVida`, `BarraCaos`, `TextoMensaje` y `Mira`) y asignarlo en `BP_Jugador` → *Clase HUD*. Sin él, el juego corre sin interfaz.
- **Tecla Q:** si el script avisa de que no pudo ponerle *Negate*, abre `IMC_Ciudad` y añádeselo a mano.
- **Inputs vacíos en `BP_Jugador`:** si en *Class Defaults → Input* aparecen vacíos, pulsa la flecha amarilla de reset en cada uno para que hereden los valores del C++.
