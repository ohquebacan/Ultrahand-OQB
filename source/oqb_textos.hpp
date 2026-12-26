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

namespace oqb {

struct Textos {
    const char *overlays, *paquetes, *ajustes, *abrir, *cerrar, *opciones, *ajustar, *listo, *elegir, *usar;
    const char *ocultos, *ocultosOverlays, *ocultosPaquetes, *volver, *ocultar, *cancelar, *controles, *controlesDesc;
    const char *vacio, *vacio1, *vacio2;
    const char *sinJuego, *juegoAbierto, *sdLibre, *memoriaLibre, *conectado, *sinRed, *otrosOverlays, *acerca, *reiniciarEn, *reiniciarEnDato;
    const char* paqueteRaiz;                // el package.ini de fábrica: la pestaña Controles
};

inline const Textos& textos(bool es) {
    static constexpr Textos ES = {
        "Overlays", "Paquetes", "Ajustes", "Abrir", "Cerrar", "Opciones", "Ajustar", "Listo", "Elegir", "Usar",
        "Ocultos", "Overlays que no se muestran", "Paquetes que no se muestran", "Volver", "Ocultar", "Cancelar",
        "Controles", "Brillo, volumen, apagar y más",
        "No hay nada instalado", "Copia tus overlays en la carpeta", "/switch/.overlays de la tarjeta SD.",
        "Sin juego abierto", "Juego abierto", "SD libre", "Memoria libre", "Conectado", "Sin red", "Otros overlays", "Acerca de", "Reiniciar en…", "Hekate y más",
        "[Pantalla y sonido]\n[Brillo]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={backlight}\nbacklight {value}\n\n"
        "[Volumen]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={volume}\nvolume {value}\n\n"
        "[Modo avión]\n;mode=toggle\n;toggle_state_condition=matching_val {airplane_state} on\non:\nairplane on\noff:\nairplane off\n\n"
        "[Energía]\n[Reposo]\nhibernate\nexit\n\n"
        "[*Reiniciar en…]\n[*Arranque de Hekate]\nini_file_source /bootloader/hekate_ipl.ini\nfilter config\nreboot boot '{ini_file_source(*)}'\n"
        "[*Otros arranques]\nini_file_source /bootloader/ini/*.ini\nfilter config\nreboot ini '{ini_file_source(*)}'\n"
        "[gap]\n;mode=table\n;background=false\n;gap=20\n[Hekate]\nreboot HEKATE\n[Hekate UMS]\nreboot UMS\n[Reiniciar]\nreboot\n\n"
        "[Energía]\n[Apagar - Mantén A]\n;hold=true\nshutdown\n" };
    static constexpr Textos EN = {
        "Overlays", "Packages", "Settings", "Open", "Close", "Options", "Adjust", "Done", "Select", "Apply",
        "Hidden", "Overlays that are not shown", "Packages that are not shown", "Back", "Hide", "Cancel",
        "Controls", "Brightness, volume, power and more",
        "Nothing is installed", "Copy your overlays to the folder", "/switch/.overlays on the SD card.",
        "No game open", "Game open", "SD free", "Free memory", "Connected", "Offline", "Other overlays", "About", "Reboot To…", "Hekate and more",
        "[Screen and sound]\n[Brightness]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={backlight}\nbacklight {value}\n\n"
        "[Volume]\n;mode=trackbar\n;device_state=handheld\n;units=%\n;on_every_tick=true\n;value={volume}\nvolume {value}\n\n"
        "[Airplane Mode]\n;mode=toggle\n;toggle_state_condition=matching_val {airplane_state} on\non:\nairplane on\noff:\nairplane off\n\n"
        "[Power]\n[Sleep Mode]\nhibernate\nexit\n\n"
        "[*Reboot To…]\n[*Boot Entry]\nini_file_source /bootloader/hekate_ipl.ini\nfilter config\nreboot boot '{ini_file_source(*)}'\n"
        "[*INI Entry]\nini_file_source /bootloader/ini/*.ini\nfilter config\nreboot ini '{ini_file_source(*)}'\n"
        "[gap]\n;mode=table\n;background=false\n;gap=20\n[Hekate]\nreboot HEKATE\n[Hekate UMS]\nreboot UMS\n[Reboot]\nreboot\n\n"
        "[Power]\n[Shutdown - Hold A]\n;hold=true\nshutdown\n" };
    return es ? ES : EN;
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
