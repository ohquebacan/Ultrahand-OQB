/********************************************************************************
 * oqb_textos.hpp - Textos de las pantallas OQB y descripción de cada overlay
 *
 *   El nombre conocido de cada overlay no se toca: la descripción es un segundo
 *   texto. Se puede ampliar o corregir sin compilar con un archivo
 *   /config/ultrahand/descripciones.ini:
 *
 *       [Nombre del overlay]
 *       es=Qué hace
 *       en=What it does
 *
 *  Licensed under GPLv2
 *  Copyright (c) 2026 OH! QUÉ BACÁN
 *  Parte de una versión modificada de Ultrahand Overlay, de ppkantorski
 *  (https://github.com/ppkantorski/Ultrahand-Overlay)
 ********************************************************************************/
#pragma once
#include <map>
#include <string>
#include <string_view>

namespace oqb {

struct Textos {
    const char *overlays, *paquetes, *ajustes, *abrir, *cerrar, *opciones, *ajustar, *listo, *elegir, *usar;
    const char *ocultos, *ocultosOverlays, *ocultosPaquetes, *volver, *ocultar, *cancelar, *controles, *controlesDesc;
    const char *vacio, *vacio1, *vacio2;
    const char *sinJuego, *juegoAbierto, *sdLibre, *memoriaLibre, *conectado, *sinRed, *otrosOverlays, *acerca, *reiniciarEn, *reiniciarEnDato, *fijarJuego;
    const char *mantenA, *ninguno, *temas, *atajoBotones, *internaLibre, *datosTecnicos, *chipMemoria, *cerrarAviso, *sonPara;
    const char* paqueteRaiz;                // el package.ini de fábrica: la pestaña Controles
};

inline const Textos& textos(bool es) {
    static constexpr Textos ES = {
        "Overlays", "Paquetes", "Ajustes", "Abrir", "Cerrar", "Opciones", "Ajustar", "Listo", "Elegir", "Usar",
        "Ocultos", "Overlays que no se muestran", "Paquetes que no se muestran", "Volver", "Ocultar", "Cancelar",
        "Controles", "Brillo, volumen, apagar y más",
        "No hay nada instalado", "Copia tus overlays en la carpeta", "/switch/.overlays de la tarjeta SD.",
        "Sin juego abierto", "Juego abierto", "SD libre", "Memoria libre", "Conectado", "Sin red", "En otros overlays", "Acerca de", "Reiniciar en…", "Hekate y más", "Fijar en este juego",
        "Mantén A", "Ninguno", "Temas", "Atajo de botones", "Interna libre", "Datos técnicos", "Chip de RAM", "Pulsa el botón - o tócalo", "Son para tu consola: ",
        "[Pantalla y sonido]\n[Brillo]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={backlight}\nbacklight {value}\n\n"
        "[Volumen]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={volume}\nvolume {value}\n\n"
        "[Modo avión]\n;mode=toggle\n;toggle_state_condition=matching_val {airplane_state} on\non:\nairplane on\noff:\nairplane off\n\n"
        "[Energía]\n[Reposo]\nhibernate\nexit\n\n"
    #ifdef __SWITCH2__   // sin hekate: solo reiniciar
        "[Reiniciar]\nreboot\n\n"
    #else
        "[*Reiniciar en…]\n[*Arranque de Hekate]\nini_file_source /bootloader/hekate_ipl.ini\nfilter config\nreboot boot '{ini_file_source(*)}'\n"
        "[*Otros arranques]\nini_file_source /bootloader/ini/*.ini\nfilter config\nreboot ini '{ini_file_source(*)}'\n"
        "[gap]\n;mode=table\n;background=false\n;gap=20\n[Hekate]\nreboot HEKATE\n[Hekate UMS]\nreboot UMS\n[Reiniciar]\nreboot\n\n"
    #endif
        "[Energía]\n[Apagar - Mantén A]\n;hold=true\nshutdown\n" };
    static constexpr Textos EN = {
        "Overlays", "Packages", "Settings", "Open", "Close", "Options", "Adjust", "Done", "Select", "Apply",
        "Hidden", "Overlays that are not shown", "Packages that are not shown", "Back", "Hide", "Cancel",
        "Controls", "Brightness, volume, power and more",
        "Nothing is installed", "Copy your overlays to the folder", "/switch/.overlays on the SD card.",
        "No game open", "Game open", "SD free", "Free memory", "Connected", "Offline", "In other overlays", "About", "Reboot To…", "Hekate and more", "Pin in this game",
        "Hold A", "None", "Themes", "Key Combo", "Internal free", "Technical data", "RAM chip", "Press the - button or tap it", "For your console: ",
        "[Screen and sound]\n[Brightness]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={backlight}\nbacklight {value}\n\n"
        "[Volume]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={volume}\nvolume {value}\n\n"
        "[Airplane Mode]\n;mode=toggle\n;toggle_state_condition=matching_val {airplane_state} on\non:\nairplane on\noff:\nairplane off\n\n"
        "[Power]\n[Sleep Mode]\nhibernate\nexit\n\n"
    #ifdef __SWITCH2__   // sin hekate: solo reiniciar
        "[Reboot]\nreboot\n\n"
    #else
        "[*Reboot To…]\n[*Boot Entry]\nini_file_source /bootloader/hekate_ipl.ini\nfilter config\nreboot boot '{ini_file_source(*)}'\n"
        "[*INI Entry]\nini_file_source /bootloader/ini/*.ini\nfilter config\nreboot ini '{ini_file_source(*)}'\n"
        "[gap]\n;mode=table\n;background=false\n;gap=20\n[Hekate]\nreboot HEKATE\n[Hekate UMS]\nreboot UMS\n[Reboot]\nreboot\n\n"
    #endif
        "[Power]\n[Shutdown - Hold A]\n;hold=true\nshutdown\n" };
    return es ? ES : EN;
}

// ---- Para qué sirve cada opción ------------------------------------------------------------
// clave: la de config.ini u overlays.ini, o la página que abre la fila
struct Linea { const char *clave, *es, *en; };
inline constexpr Linea LINEAS[] = {
    // Ajustes
    { "key_combo",                    "Botones que lo abren",                  "Buttons that open it" },
    { "languageMenu",                 "El mismo de la consola",                "Same as the console" },
    { "otroIdioma",                   "El de los textos del menú",             "For the text in the menus" },
    { "notificationsMenu",            "Avisos que salen en pantalla",          "Messages on the screen" },
    { "systemMenu",                   "Datos de la consola y memoria",         "Console details and memory" },
    { "softwareUpdateMenu",           "Versión y créditos",                    "Version and credits" },
    { "themeMenu",                    "Los colores del menú",                  "Menu colors" },
    { "soundsMenu",                   "Lo que suena al moverte",               "What you hear as you move" },
    { "wallpaperMenu",                "Imagen detrás del menú",                "Picture behind the menu" },
    { "glassMenu",                    "El juego se ve borroso detrás del menú", "The game, blurred, behind the menu" },
    { "widgetMenu",                   "Hora, batería y temperatura",           "Time, battery and temperature" },
    { "miscMenu",                     "Gestos, vibración y menú",              "Gestures, vibration and menu" },
    // Más opciones
    { "launch_combos",                "Abre un overlay con sus botones",       "Open an overlay with its buttons" },
    { "swipe_to_open",                "Con el dedo, desde el borde",           "With a finger, from the edge" },
    { "ounce_chat_hold_ms",           "El botón C del mando",                  "The C button" },
    { "home_shortcut",                "En Ajustes: cierra y va a HOME",        "+ in Settings: close, go HOME" },
    { "stick_navigation",             "Además de las flechas",                 "As well as the arrows" },
    { "button_haptics",               "Al moverte y al elegir",                "When you move and select" },
    { "touch_haptics",                "Al usar la pantalla táctil",            "When you use the touch screen" },
    { "hold_duration",                "Para apagar, eliminar y similares",     "To shut down, delete and so on" },
    { "hide_user_guide",              "Qué hace cada botón",                   "What each button does" },
    { "right_alignment",              "Sale del lado derecho",                 "Opens on the right" },
    { "hide_hidden",                  "Al final de la lista de overlays",      "At the end of the overlay list" },
    { "hide_delete",                  "En las opciones de cada overlay",       "In each overlay's options" },
#ifdef __SWITCH2__
    { "hide_unsupported",             "Los que no son para Switch 2",          "Not made for Switch 2" },
#else
    { "hide_unsupported",             "Los que no van en tu Atmosphère",       "Not made for your Atmosphère" },
#endif
    { "opaque_screenshots",           "El juego no se ve tras el menú",        "No game behind the menu" },
    { "auto_ntp_sync",                "Evita fallos en las descargas",         "Avoids failed downloads" },
    { "master_volume_mode",           "Dónde se aplica",                       "Where it applies" },
    // Notificaciones
    { "silence_notifications",        "Se ven, pero no suenan",                "Shown, but with no sound" },
    { "startup_notification",         "Dice que Ultrahand ya inició",          "Says Ultrahand has started" },
    { "notifications",                "Deja que otras apps te avisen",         "Let other apps notify you" },
    { "notifications_hotkey",         "Mantén el botón - por 4 s",             "Hold the - button for 4 s" },
    { "notifications_switch_2_style", "Cambia el aspecto de los avisos",       "Changes how they look" },
    { "max_notifications",            "Cuántos caben en la pantalla",          "How many fit on the screen" },
    // Barra de arriba
    { "hide_clock",                   "La hora de la consola",                 "The console's time" },
    { "hide_soc_temp",                "Procesador y gráficos",                 "Processor and graphics" },
    { "hide_pcb_temp",                "El interior de la consola",             "Inside the console" },
    { "hide_battery",                 "Porcentaje de carga",                   "Charge percentage" },
    { "hide_widget_backdrop",         "Fondo detrás de los datos",             "Box behind the details" },
    { "hide_widget_border",           "Línea alrededor del recuadro",          "Line around the box" },
    { "dynamic_widget_border",        "Con colores que se mueven",             "With moving colors" },
    { "dynamic_widget_colors",        "La temperatura cambia de color",        "The temperature changes color" },
    { "center_widget_alignment",      "Apagado: van a la derecha",             "Off: they go on the right" },
    { "extended_widget_backdrop",     "Llega casi hasta el borde",             "Reaches almost to the edge" },
    // Tema
    { "edge_line",                    "Separa el menú del juego",              "Between the menu and the game" },
    { "hide_overlay_versions",        "A la derecha de cada uno",              "To the right of each one" },
    { "hide_package_versions",        "A la derecha de cada uno",              "To the right of each one" },
    { "clean_version_labels",         "Solo el número: 1.4.3",                 "Just the number: 1.4.3" },
    { "dynamic_tables",               "Borde con colores que se mueven",       "Border with moving colors" },
    { "text_border",                  "Se leen mejor sobre el juego",          "Easier to read over the game" },
    { "bottom_line",                  "Encima de los botones",                 "Above the buttons" },
    { "divider_lines",                "Separan cada opción",                   "Between the options" },
    { "selection_bg",                 "Pinta la fila elegida",                 "Fills the selected row" },
    { "selection_text",               "Cambia de color",                       "Changes color" },
    { "selection_value",              "Cambia de color",                       "Changes color" },
    { "switch_2_style",               "Marco redondeado al elegir",            "Rounded frame on selection" },
    // Sistema y Herramientas
    { "overlay_memory",               "Con más, hay fondos y mejor color",     "More: wallpapers, better color" },
    { "exit_overlays",                "Hasta que reinicies la consola",        "Until you restart the console" },
    { "restore_defaults",             "Ajustes, tema, fondo y sonidos",        "Settings, theme and sounds" },
    { "restore_root",                 "Como venían de fábrica",                "The Controls tab" },
    { "clean_inis",                   "De overlays que ya no tienes",          "Overlays you no longer have" },
    { "dot_clean",                    "Archivos ._ y .DS_Store",               "._ and .DS_Store files" },
    { "ntp_sync",                     "La toma de internet",                   "Taken from the internet" },
    // Opciones de un overlay o paquete
    { "fijar",                        "Sale arriba cuando lo juegas",          "On top while you play it" },
    { "atajo",                        "Lo abre sin pasar por el menú",         "Opens it without the menu" },
    { "hide",                         "Lo pasa a la lista de ocultos",         "Moves it to the hidden list" },
    { "priority",                     "Número más bajo, sale más arriba",      "Lower number, higher up" },
    { "eliminar",                     "Lo borra de la tarjeta SD",             "Erases it from the SD card" },
    { "use_launch_args",              "Los que tiene en overlays.ini",         "The ones in overlays.ini" },
    { "modes",                        "Cada uno con su atajo",                 "Each one with its shortcut" },
    { "force_support",                "Es antiguo: puede fallar",              "It is old: it may fail" },
    { "options",                      "Inicio rápido y comandos",              "Quick launch and commands" },
    { "use_quick_launch",             "Con su atajo, sin comandos al abrir",   "From its combo: no boot commands" },
    { "use_boot_package",             "Los que ejecuta al entrar",             "Run when you go in" },
    { "use_exit_package",             "Los que ejecuta al volver",             "Run when you go back" },
    { "use_logging",                  "Guarda los fallos en un archivo",       "Saves errors to a file" },
};
inline const char* linea(std::string_view clave, bool es) {
    for (const auto& l : LINEAS) if (clave == l.clave) return es ? l.es : l.en;
    return "";
}

struct Ficha { std::string desc; bool conocida = false; };

inline std::string minusculas(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c + 32);
    return s;
}

// propias: el archivo descripciones.ini ya leído (secciones con el nombre tal como se ve)
inline Ficha ficha(const std::string& nombre, bool es, const std::map<std::string, std::map<std::string, std::string>>& propias) {
    struct Fija { const char *nombre, *es, *en; };
    static constexpr Fija F[] = {
        { "status monitor",   "FPS, temperatura y batería", "FPS, temperature and battery" },
        { "sys-clk",          "Velocidad de la consola",    "Console speed" },
        { "sys-clk-oc",       "Velocidad de la consola",    "Console speed" },
        { "horizon oc",       "Velocidad de la consola",    "Console speed" },
        { "perfiles oqb horizon oc", "Más velocidad o más batería", "More speed or more battery" },
        { "fpslocker",        "Límite de FPS",              "FPS limit" },
        { "nx-fancontrol",    "Ventilador",                 "Fan" },
        { "reversenx-rt",     "Modo portátil o TV",         "Handheld or TV mode" },
        { "fizeau",           "Color de la pantalla",       "Screen color" },
        { "sys-tune",         "Música de fondo",            "Background music" },
        { "mastervolume",     "Volumen general",            "Overall volume" },
        { "ultragb",          "Juegos de Game Boy",         "Game Boy games" },
        { "tetris",           "",                           "" },
        { "tetris-overlay",   "",                           "" },
        { "edizon",           "Trucos para juegos",         "Game cheats" },
        { "breezehand",       "Trucos para juegos",         "Game cheats" },
        { "emuiibo",          "Amiibo virtuales",           "Virtual amiibo" },
        { "ldn_mitm",         "Juego local por red",        "Local play over LAN" },
        { "quickntp",         "Pone la hora correcta",      "Sets the right time" },
        { "quick reboot",     "Reiniciar la consola",       "Restart the console" },
        { "sysmodules",       "Módulos en segundo plano",   "Background modules" },
        { "sys-patch",        "Parches del sistema",        "System patches" },
        { "dns-mitm manager", "Filtro de conexiones",       "Connection filter" },
        { "parental control", "",                           "" },
    };
    Ficha r;
    const std::string n = minusculas(nombre);
    for (const auto& f : F) if (n == f.nombre) { r = { es ? f.es : f.en, true }; break; }
    for (const auto& [seccion, datos] : propias) {
        if (minusculas(seccion) != n) continue;
        r.conocida = true;
        if (const auto d = datos.find(es ? "es" : "en"); d != datos.end()) r.desc = d->second;
    }
    return r;
}

}   // namespace oqb
