# crear_ciudad.py
# Crea en /Game/Level/L_Ciudad una ciudad de 10 x 10 cuadras con un orbe,
# la salida del Jugador y los NPC. Se puede ejecutar varias veces: borra lo
# que creó antes (todo lo marcado con la etiqueta "CiudadGen").
#
# Cómo ejecutarlo en el editor:
#   Output Log -> cambia "Cmd" a "Python" -> escribe:  import crear_ciudad; crear_ciudad.main()
#   (o Tools -> Execute Python Script... y elige este archivo)

import random
import unreal

# ---------------------------------------------------------------- Ajustes
NIVEL = "/Game/Level/L_Ciudad"
CARPETA = "/Game/Ciudad"            # assets que crea el script
CUADRAS = 10
TAM_CUADRA = 1500.0                 # cm: 10 m de edificio + 5 m de calle
ALTURA_MIN, ALTURA_MAX = 3.0, 25.0  # metros, edificios normales
ALTURA_ORBE = (28.0, 40.0)          # metros, el edificio del orbe
NUM_NPCS = 100
SEMILLA = None                      # pon un número para repetir la misma ciudad
ETIQUETA = "CiudadGen"

BP_PERSONAJE_PLANTILLA = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"
BP_JUGADOR = "/Game/Characters/BP_Jugador"

actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assets = unreal.EditorAssetLibrary
herramientas = unreal.AssetToolsHelpers.get_asset_tools()


# ---------------------------------------------------------------- Utilidades
def log(msg):
    unreal.log("[crear_ciudad] " + msg)


def aviso(msg):
    unreal.log_warning("[crear_ciudad] " + msg)


def crear(clase, x, y, z, carpeta, nombre=None, yaw=0.0):
    a = actores.spawn_actor_from_class(clase, unreal.Vector(x, y, z), unreal.Rotator(0, 0, yaw))
    a.set_editor_property("tags", [unreal.Name(ETIQUETA)])
    a.set_folder_path(unreal.Name("Ciudad/" + carpeta))
    if nombre:
        a.set_actor_label(nombre)
    return a


def borrar_lo_anterior():
    viejos = [a for a in actores.get_all_level_actors() if unreal.Name(ETIQUETA) in a.tags]
    if viejos:
        actores.destroy_actors(viejos)
        log("Borrados %d actores de la ejecucion anterior" % len(viejos))


def asset_nuevo(nombre, clase, fabrica):
    ruta = CARPETA + "/" + nombre
    if assets.does_asset_exist(ruta):
        return assets.load_asset(ruta)
    return herramientas.create_asset(nombre, CARPETA, clase, fabrica)


# ---------------------------------------------------------------- Apariencia
def datos_maniqui():
    """Lee malla, animacion e inputs del personaje de la plantilla."""
    clase = assets.load_blueprint_class(BP_PERSONAJE_PLANTILLA)
    if not clase:
        aviso("No encuentro %s: Jugador y NPC quedaran sin malla" % BP_PERSONAJE_PLANTILLA)
        return None
    cdo = unreal.get_default_object(clase)
    malla = cdo.get_editor_property("mesh")
    d = {
        "malla": malla.get_editor_property("skeletal_mesh_asset"),
        "anim": malla.get_editor_property("anim_class"),
        "pos": malla.get_editor_property("relative_location"),
        "rot": malla.get_editor_property("relative_rotation"),
        "inputs": {},
    }
    for p in ("jump_action", "move_action", "look_action", "mouse_look_action"):
        try:
            d["inputs"][p] = cdo.get_editor_property(p)
        except Exception:
            pass
    return d


def vestir(personaje, d):
    if not d:
        return
    malla = personaje.get_editor_property("mesh")
    if d["malla"]:
        malla.set_skeletal_mesh_asset(d["malla"])
    if d["anim"]:
        malla.set_animation_mode(unreal.AnimationMode.ANIMATION_BLUEPRINT)
        malla.set_anim_instance_class(d["anim"])
    malla.set_relative_location_and_rotation(d["pos"], d["rot"], False, True)


# ---------------------------------------------------------------- Input
def crear_inputs():
    """IA_Escalar (E/Q), IA_Golpear (clic izq.) e IMC_Ciudad."""
    try:
        escalar = asset_nuevo("IA_Escalar", unreal.InputAction, unreal.InputAction_Factory())
        golpear = asset_nuevo("IA_Golpear", unreal.InputAction, unreal.InputAction_Factory())
        escalar.set_editor_property("value_type", unreal.InputActionValueType.AXIS1D)
        golpear.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)

        ruta_imc = CARPETA + "/IMC_Ciudad"
        nuevo = not assets.does_asset_exist(ruta_imc)
        imc = asset_nuevo("IMC_Ciudad", unreal.InputMappingContext, unreal.InputMappingContext_Factory())
        if nuevo:
            imc.map_key(escalar, tecla("E"))
            imc.map_key(escalar, tecla("Q"))
            imc.map_key(golpear, tecla("LeftMouseButton"))
            if not negar_ultima_q(imc):
                aviso("Abre IMC_Ciudad y pon el modificador Negate a la tecla Q")
        for a in (escalar, golpear, imc):
            assets.save_loaded_asset(a)
        return escalar, golpear, imc
    except Exception as e:
        aviso("No pude crear los inputs (%s). Crealos a mano: IA_Escalar, IA_Golpear, IMC_Ciudad" % e)
        return None, None, None


def tecla(nombre):
    k = unreal.Key()
    k.set_editor_property("key_name", unreal.Name(nombre))
    return k


def negar_ultima_q(imc):
    """Pone Negate a la tecla Q. El nombre de la propiedad cambia entre versiones."""
    negar = unreal.new_object(unreal.InputModifierNegate, outer=imc)
    for contenedor in ("default_key_mappings", None):
        try:
            datos = imc.get_editor_property(contenedor) if contenedor else imc
            lista = list(datos.get_editor_property("mappings"))
            for m in lista:
                if str(m.get_editor_property("key").get_editor_property("key_name")) == "Q":
                    m.set_editor_property("modifiers", [negar])
            datos.set_editor_property("mappings", lista)
            if contenedor:
                imc.set_editor_property(contenedor, datos)
            return True
        except Exception:
            continue
    return False


# ---------------------------------------------------------------- Modo de juego
def crear_modo_de_juego():
    """BP_ModoCiudad: hijo de ModoCiudad con el PlayerController de la plantilla."""
    ruta = CARPETA + "/BP_ModoCiudad"
    if not assets.does_asset_exist(ruta):
        fabrica = unreal.BlueprintFactory()
        fabrica.set_editor_property("parent_class", unreal.ModoCiudad)
        bp = herramientas.create_asset("BP_ModoCiudad", CARPETA, None, fabrica)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    clase = assets.load_blueprint_class(ruta)
    cdo = unreal.get_default_object(clase)
    jugador = assets.load_blueprint_class(BP_JUGADOR)
    if jugador:
        cdo.set_editor_property("default_pawn_class", jugador)   # aparece en Salida_Jugador
    else:
        aviso("No encuentro %s: se usara la clase C++ Jugador sin malla" % BP_JUGADOR)
        cdo.set_editor_property("default_pawn_class", unreal.Jugador)
    cdo.set_editor_property("clase_edificio", unreal.Edificio)
    cdo.set_editor_property("clase_orbe", unreal.Orbe)
    cdo.set_editor_property("clase_npc", unreal.NPC)
    assets.save_asset(ruta)
    return clase


# ---------------------------------------------------------------- Escena
def crear_entorno():
    tiene_luz = any(isinstance(a, unreal.DirectionalLight) for a in actores.get_all_level_actors())

    suelo = crear(unreal.StaticMeshActor, 0, 0, 0, "Entorno", "Suelo")
    suelo.static_mesh_component.set_static_mesh(assets.load_asset("/Engine/BasicShapes/Plane"))
    lado = (CUADRAS + 1) * TAM_CUADRA / 100.0
    suelo.set_actor_scale3d(unreal.Vector(lado, lado, 1))

    if not tiene_luz:
        sol = crear(unreal.DirectionalLight, 0, 0, 2000, "Entorno", "Sol")
        sol.set_actor_rotation(unreal.Rotator(0, -50, 30), False)
        sol.light_component.set_editor_property("atmosphere_sun_light", True)
        crear(unreal.SkyAtmosphere, 0, 0, 0, "Entorno", "Cielo")
        cielo = crear(unreal.SkyLight, 0, 0, 0, "Entorno", "LuzCielo")
        cielo.light_component.set_editor_property("real_time_capture", True)

    nav = crear(unreal.NavMeshBoundsVolume, 0, 0, 1000, "Entorno", "NavMesh")
    # El cubo por defecto del volumen mide 200 cm
    nav.set_actor_scale3d(unreal.Vector(lado * 100 / 200.0, lado * 100 / 200.0, 30))


def crear_ciudad():
    edificios = []
    for x in range(CUADRAS):
        for y in range(CUADRAS):
            px = (x - CUADRAS / 2.0 + 0.5) * TAM_CUADRA
            py = (y - CUADRAS / 2.0 + 0.5) * TAM_CUADRA
            e = crear(unreal.Edificio, px, py, 0, "Edificios", "Edificio_%02d_%02d" % (x, y))
            altura = random.uniform(ALTURA_MIN, ALTURA_MAX)
            e.set_editor_property("altura_objetivo", altura)
            e.fijar_altura(altura)
            edificios.append(e)
    log("Creados %d edificios" % len(edificios))
    return edificios


def crear_orbe(edificios):
    e = random.choice(edificios)
    altura = random.uniform(*ALTURA_ORBE)
    e.set_editor_property("altura_objetivo", altura)
    e.fijar_altura(altura)
    techo = e.get_techo()
    orbe = crear(unreal.Orbe, techo.x, techo.y, techo.z + 100, "Juego", "Orbe")
    e.set_editor_property("objeto_encima", orbe)
    log("Orbe sobre %s a %.1f m" % (e.get_actor_label(), altura))


def crear_jugador():
    # El origen es un cruce de calles: ahi nunca hay edificio.
    # El modo de juego hace aparecer BP_Jugador aqui (controles e HUD vienen del Blueprint/C++).
    crear(unreal.PlayerStart, 0, 0, 100, "Juego", "Salida_Jugador")


def crear_npcs(edificios, maniqui):
    for i in range(NUM_NPCS):
        e = random.choice(edificios)
        loc = e.get_actor_location()
        # A media cuadra del edificio = centro de la calle, con un desvio al azar
        lado = random.choice([(1, 0), (-1, 0), (0, 1), (0, -1)])
        desvio = random.uniform(-400, 400)
        x = loc.x + lado[0] * TAM_CUADRA / 2 + lado[1] * desvio
        y = loc.y + lado[1] * TAM_CUADRA / 2 + lado[0] * desvio
        n = crear(unreal.NPC, x, y, 100, "NPCs", "NPC_%02d" % i, yaw=random.uniform(0, 360))
        # Malla, animaciones y combate vienen del constructor C++ de ANPC
    log("Creados %d NPC" % NUM_NPCS)


# ---------------------------------------------------------------- Principal
def main():
    random.seed(SEMILLA)
    if not niveles.load_level(NIVEL):
        unreal.log_error("[crear_ciudad] No pude abrir " + NIVEL)
        return

    with unreal.ScopedEditorTransaction("Crear ciudad"):
        borrar_lo_anterior()
        maniqui = datos_maniqui()
        escalar, golpear, imc = crear_inputs()
        modo = crear_modo_de_juego()

        crear_entorno()
        edificios = crear_ciudad()
        crear_orbe(edificios)
        crear_jugador()
        crear_npcs(edificios, maniqui)
        # Baraja alturas, orbe y NPC cada vez que empieza la partida
        crear(unreal.InicializadorMundo, 0, 0, 300, "Juego", "InicializadorMundo")

        mundo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        mundo.get_world_settings().set_editor_property("default_game_mode", modo)

    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    log("Listo. Pulsa P en el viewport para ver el NavMesh (verde) y dale a Play.")


if __name__ == "__main__":
    main()
