// Dibuja las páginas en el ordenador con el mismo código que la consola.
// Uso: pantallas <tema.ini> <salida.rgb> <inicio|sinjuego|paquetes|controles|fijado|opciones|vacio|tema|barras|paquete>
//      pantallas <tema.ini> <salida.rgb> <ajustes|mas|avisos|barra|aspecto|overlay|sistema|herramientas> <bajado> <fila elegida> [en]
// La segunda forma son las páginas de Ajustes, con los textos de la consola; avisa de los que no caben.
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../lib/libultrahand/libtesla/include/stb_truetype.h"
#include "../../source/oqb_dibujo.hpp"
#include "../../source/oqb_textos.hpp"
#include <cstdio>
#include <fstream>
#include <map>
using namespace oqb;
// FINO=1 en el entorno: como Switch 2, a 672 x 1080 con las mismas medidas
static const bool kFino = std::getenv("FINO") != nullptr;
static const int kW = kFino ? kAncho * 3 / 2 : kAncho, kH = kFino ? kAlto * 3 / 2 : kAlto;
struct Lienzo {
    Tono f[kAlto * 3 / 2][kAncho * 3 / 2]; std::array<int, 4> z{0, kH, 0, kW}; std::vector<std::array<int, 4>> pila;
    static inline int hondo = 0;
    static bool fino() { return kFino && !hondo; }
    static int fx(int v) { return (v * 3) >> 1; }
    static int fy(int v) { return (v * 3) >> 1; }
    struct Real { const bool si = fino(); Real() { hondo += si; } ~Real() { hondo -= si; } Real(const Real&) = delete; };
    static Real real() { return Real(); }
    static void tramo(int& p, int& n) { const int a = fx(p), b = n > 0 && n <= 2 ? a + (n * 3 + 1) / 2 : fx(p + n); p = a; n = b - a; }
    static int m(int a, int b, int t) { return (a * (15 - t) + b * t + 7) / 15; }
    void pixel(int x, int y, Tono c, int a) {
        if (fino()) { const Real g; for (int j = fy(y); j < fy(y + 1); ++j) for (int i = fx(x); i < fx(x + 1); ++i) pixel(i, j, c, a); return; }
        if (x < z[2] || x >= z[3] || y < z[0] || y >= z[1]) return;
        Tono& d = f[y][x]; d = { uint8_t(m(d.r,c.r,a)), uint8_t(m(d.g,c.g,a)), uint8_t(m(d.b,c.b,a)) };
    }
    void rect(int x, int y, int w, int h, Tono c) { const bool es = fino(); if (es) { tramo(x, w); tramo(y, h); } const Real g; for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) pixel(i, j, c, 15); }
    int otro(uint32_t, int px, int, int, Tono, bool) { return px / 2; }
    void recorta(int a, int b, int c = 0, int d = kAncho) { pila.push_back(z); if (kFino) { a = fy(a); b = fy(b); c = fx(c); d = fx(d); } z = { std::max(a, z[0]), std::min(b, z[1]), std::max(c, z[2]), std::min(d, z[3]) }; }
    void suelta() { z = pila.back(); pila.pop_back(); }
};
#define ULTRAHAND_OUNCE_BACKEND 1   // también los textos que solo salen en Switch 2
// Los nombres: en español los de oqb_espanol.hpp; en inglés, los de la tabla de Ultrahand
static std::string nombre(const char* var, bool es) {
    #define ES(v, t) { #v, t },
    static const std::map<std::string, std::string> E = {
        #include "../../source/oqb_espanol.hpp"
    };
    #undef ES
    #define LANG(v, t) { #v, t },
    #define IS_LAUNCHER_DIRECTIVE 1
    #define USING_WIDGET_DIRECTIVE 1
    static const std::map<std::string, std::string> I = {
        #include "../../lib/libultrahand/libultra/include/lang_table.hpp"
    };
    #undef LANG
    return (es ? E : I).at(var);
}
static void ajustes(Lienzo& l, Dibujo<Lienzo>& d, const Paleta& p, const std::string& m, int baja, int elegida, bool es) {
    const Textos& t = textos(es); const bool prin = m == "ajustes"; const auto N = [es](const char* v) { return nombre(v, es); };
    int z[3][2]; if (prin) d.pestanas({ t.overlays, t.controles, t.ajustes }, 2, z); else l.rect(0, kCabecera - 1, kAncho, 1, p.linea);
    const int arriba = prin ? kListaY : kCabecera; int y = arriba - baja, n = 0; bool enBarra = false;
    l.recorta(arriba, kPieY);
    const auto cabe = [&](Letra f, int px, const std::string& s, float sitio) { if (d.mide(f, px, s) > sitio) std::printf("NO CABE en %s (%d de %d): %s\n", m.c_str(), int(d.mide(f, px, s)), int(sitio), s.c_str()); };
    const auto fila = [&](const std::string& nom, const char* clave, const std::string& val = "", int inter = -1, bool gris = false, const std::string& atajo = "") {
        const bool sel = n++ == elegida; const std::string lin = linea(clave, es); if (sel) d.seleccion(y, kFila);
        const float fin = inter >= 0 ? kDerecha0 - 58 : kDerecha0, sitio = fin - 31 - (val.empty() ? 0 : d.mide(Letra::Media, 21, val) + 14);
        if (lin.empty()) std::printf("SIN LINEA: %s\n", clave); cabe(Letra::Media, 23, nom, sitio); cabe(Letra::Media, 18, lin, sitio);
        d.filaExplicada(y, nom, sel ? p.selTexto : p.texto, lin, val, gris ? p.gris : sel ? p.selTexto : p.acento, atajo, 0, fin);
        if (inter >= 0) d.interruptor(kDerecha0 - 44, y + kFila / 2, inter, false); y += kFila; };
    const auto barra = [&](const std::string& nom, const char* clave, const char* val, float f, int pasos) {
        const bool sel = n++ == elegida; const std::string lin = linea(clave, es); if (sel) { d.seleccion(y, kDeslizadorLinea); enBarra = true; } cabe(Letra::Media, 18, lin, 386);
        d.deslizador(y, nom, val, { 31, 386, y + kDeslizadorLinea - 25, f, pasos, false }, sel, lin); y += kDeslizadorLinea; };
    const auto sec = [&](const std::string& s, const std::string& val = "") { d.seccion(y, s, val, p.gris); y += kSeccion; };
    const auto datos = [&](const std::vector<Dato>& f) { d.tabla(y, f); y += d.altoTabla(int(f.size())); };
    const std::string A = t.mantenA; std::vector<Boton> pie{ {'A', t.elegir}, {'B', t.volver} };
    if (prin) {
        sec(N("MAIN_SETTINGS")); fila(N("KEY_COMBO"), "key_combo", "", -1, false, std::string("L + ") + kAbajo + " + RS"); fila(N("LANGUAGE"), "languageMenu", N("SPANISH"));
        fila(N("NOTIFICATIONS"), "notificationsMenu"); fila(N("SYSTEM"), "systemMenu"); fila(t.acerca, "softwareUpdateMenu");
        sec(N("UI_SETTINGS")); fila(N("THEME"), "themeMenu", "Miami"); fila(N("SOUNDS"), "soundsMenu", N("DEFAULT")); fila(N("WALLPAPER"), "wallpaperMenu", t.ninguno); fila(N("FROSTED_GLASS"), "glassMenu");
        fila(N("WIDGET"), "widgetMenu"); fila(N("MISCELLANEOUS"), "miscMenu");
    } else if (m == "mas") {
        sec(N("INPUT_SETTINGS")); fila(N("LAUNCH_COMBOS"), "launch_combos", "", 1); fila(N("SWIPE_TO_OPEN"), "swipe_to_open", "", 1); if (kFino) fila(N("HOLD_C_TO_OPEN"), "ounce_chat_hold_ms", "", 1); fila(N("HOME_SHORTCUT"), "home_shortcut", "", 1); fila(N("STICK_NAVIGATION"), "stick_navigation", "", 1);
        fila(N("BUTTON_HAPTICS"), "button_haptics", "", 0); fila(N("TOUCH_HAPTICS"), "touch_haptics", "", 1); barra(N("HOLD_DURATION"), "hold_duration", "2.0 s", 3 / 9.f, 10);
        sec(N("MENU_SETTINGS")); fila(N("RIGHT_SIDE_MODE"), "right_alignment", "", 0); fila(N("SHOW_HIDDEN"), "hide_hidden", "", 1); fila(N("SHOW_DELETE"), "hide_delete", "", 1); fila(N("SHOW_UNSUPPORTED"), "hide_unsupported", "", 1);
        sec(N("FEATURE_SETTINGS")); fila(N("OPAQUE_SCREENSHOTS"), "opaque_screenshots", "", 1); fila(N("NTP_SYNC_DOWNLOADS"), "auto_ntp_sync", "", 1); fila(N("MASTER_VOLUME"), "master_volume_mode", N("BOTH"));
    } else if (m == "avisos") {
        sec(N("NOTIFICATION_SETTINGS")); fila(N("SILENCE_NOTIFICATIONS"), "silence_notifications", "", 0); fila(N("STARTUP_NOTIFICATION"), "startup_notification", "", 0); fila(N("API_NOTIFICATIONS"), "notifications", "", 1);
        fila(N("API_TOGGLE_HOTKEY"), "notifications_hotkey", "", 1); fila(N("SWITCH_2_STYLE"), "notifications_switch_2_style", "", 1); barra(N("MAX_SLOTS"), "max_notifications", "8", 1, 8);
        sec(N("USER_GUIDE")); datos({ {N("DISMISS_NOTIFICATION"), t.cerrarAviso} });
    } else if (m == "barra") {
        sec(N("WIDGET_ITEMS")); fila(N("CLOCK"), "hide_clock", "", 1); fila(N("SOC_TEMPERATURE"), "hide_soc_temp", "", 1); fila(N("PCB_TEMPERATURE"), "hide_pcb_temp", "", 0); fila(N("BATTERY"), "hide_battery", "", 1);
        sec(t.otrosOverlays); fila(N("BACKDROP"), "hide_widget_backdrop", "", 1); fila(N("BORDER"), "hide_widget_border", "", 1); fila(N("DYNAMIC_BORDER"), "dynamic_widget_border", "", 0);
        fila(N("DYNAMIC_TEMPS"), "dynamic_widget_colors", "", 1); fila(N("CENTER_ALIGNMENT"), "center_widget_alignment", "", 1); fila(N("EXTENDED_BACKDROP"), "extended_widget_backdrop", "", 0);
    } else if (m == "aspecto") {
        pie.push_back({kIzquierda, t.temas}); sec(N("THEME_SETTINGS")); fila(N("EDGE_LINE"), "edge_line", "", 0);
        sec(N("VERSION_SETTINGS")); fila(N("OVERLAY_VERSIONS"), "hide_overlay_versions", "", 1); fila(N("PACKAGE_VERSIONS"), "hide_package_versions", "", 1); fila(N("CLEAN_VERSIONS"), "clean_version_labels", "", 0);
        sec(t.otrosOverlays); fila(N("DYNAMIC_TABLES"), "dynamic_tables", "", 1); fila(N("TEXT_BORDER"), "text_border", "", 1); fila(N("BOTTOM_LINE"), "bottom_line", "", 0); fila(N("DIVIDER_LINES"), "divider_lines", "", 0);
        fila(N("SELECTION_BACKGROUND"), "selection_bg", "", 1); fila(N("SELECTION_TEXT"), "selection_text", "", 0); fila(N("SELECTION_VALUE"), "selection_value", "", 0); fila(N("SWITCH_2_STYLE"), "switch_2_style", "", 1);
    } else if (m == "overlay") {
        sec(t.juegoAbierto, "Tears of the Kingdom"); fila(t.fijarJuego, "fijar", "", 1);
        sec("Horizon OC", "2.0.0"); fila(t.atajoBotones, "atajo", t.ninguno, -1, true); fila(N("HIDE_OVERLAY"), "hide", "", 0); fila(N("SORT_PRIORITY"), "priority", "20"); fila(N("DELETE_OVERLAY"), "eliminar", A, -1, true);
    } else if (m == "raras") {               // las que salen solo en algunos overlays y paquetes
        fila(N("LAUNCH_ARGUMENTS"), "use_launch_args", "", 0); fila(N("LAUNCH_MODES"), "modes"); fila(N("FORCE_AMS110_SUPPORT"), "force_support", "", 0); fila(N("OPTIONS"), "options"); fila(N("USER_GUIDE"), "hide_user_guide", "", 1);
        fila(N("QUICK_LAUNCH"), "use_quick_launch", "", 0); fila(N("BOOT_COMMANDS"), "use_boot_package", "", 1); fila(N("EXIT_COMMANDS"), "use_exit_package", "", 1); fila(N("ERROR_LOGGING"), "use_logging", "", 0); fila(N("HIDE_PACKAGE"), "hide", "", 0); fila(N("DELETE_PACKAGE"), "eliminar", A, -1, true);
    } else if (m == "sistema") {
        pie.push_back({kDerecha, N("TOOLS")}); sec(N("DEVICE_INFO")); if (kFino) datos({ {N("FIRMWARE"), "23.0.1"}, {"kaiHEN", "1.0.0"}, {N("LOCAL_IP"), "192.168.1.20"} }); else datos({ {N("FIRMWARE"), "23.6.0"}, {"Atmosphère", "1.12.3"}, {"hekate", "6.5.2"}, {N("LOCAL_IP"), "192.168.1.20"} });
        datos({ {N("MODEL"), kFino ? "Switch 2" : "Lite (Mariko)"}, {N("MEMORY"), kFino ? "12 GB" : "4 GB"}, {N("STORAGE"), "emuMMC"}, {t.internaLibre, "12.4 GB"}, {t.sdLibre, "48.2 GB"} });
        sec(N("SYSTEM_RAM"), "4.3 MB " + N("FREE")); barra(N("OVERLAY_MEMORY"), "overlay_memory", "8 MB", 2 / 3.f, 4); fila(N("EXIT_OVERLAY_SYSTEM"), "exit_overlays", A, -1, true);
    } else if (m == "herramientas") {
        pie.push_back({kIzquierda, N("SYSTEM")}); sec(N("TOOLS")); fila(N("RESTORE_DEFAULTS"), "restore_defaults", A, -1, true); fila(N("RESTORE_ROOT_PKG"), "restore_root", A, -1, true);
        fila(N("CLEAN_INIS"), "clean_inis", A, -1, true); fila(N("DOT_CLEAN_SD"), "dot_clean", A, -1, true); fila(N("NTP_SYNC_TIME"), "ntp_sync", A, -1, true);
        sec(t.datosTecnicos, "CPU · GPU · SOC"); datos({ {"Speedo", "1620 · 1580 · 1650"}, {"IDDQ", "88 · 92 · 90"}, {"RAM", "LPDDR4X 4266 Mbps"}, {t.chipMemoria, "Samsung K4U6E3S4AM-MGCJ"} });
    }
    if (y > kPieY) d.difumina();
    l.suelta(); if (enBarra) pie[0].texto = t.ajustar; d.pie(pie);
}
int main(int n, char** v) {
    std::map<std::string, std::string> t; std::ifstream in(v[1]); std::string s;
    while (std::getline(in, s)) if (auto i = s.find('='); i != s.npos) t[s.substr(0, i)] = s.substr(i + 1);
    auto q = [&](const char* k) { const int n = std::stoi(t.at(k), nullptr, 16); return Tono{ uint8_t(n >> 20 & 15), uint8_t(n >> 12 & 15), uint8_t(n >> 4 & 15) }; };
    const Paleta p{ q("bg_color"), q("table_bg_color"), q("separator_color"), q("header_text_color"), q("trackbar_full_color"), q("logo_color_2"),
        q("selection_bg_color"), q("selection_text_color"), q("text_color"), q("banner_version_text_color"), q("bottom_button_color"), q("trackbar_empty_color") };
    static Lienzo l; l.rect(0, 0, kAncho, kAlto, p.fondo);
    Dibujo d(l, p); const std::string m = v[3];
    if (n > 5) { d.cabecera("33°C", "100 %", "21:22"); ajustes(l, d, p, m, std::atoi(v[4]), std::atoi(v[5]), n < 7); }
    else {
    const bool fij = m == "fijado", ini = fij || m == "inicio" || m == "sinjuego" || m == "vacio", princ = ini || m == "paquetes" || m == "controles";
    int z[3][2];
    if (m == "paquete") d.titulo("Paquete con un nombre muy largo", "1.4.2  Ultrahand Package", 0);
    else d.cabecera("33°C", "100 %", "21:22");
    if (princ) d.pestanas({ "Overlays", m == "controles" ? "Controles" : "Paquetes", "Ajustes" }, ini ? 0 : m == "paquetes" || m == "controles" ? 1 : 2, z); else l.rect(0, kCabecera - 1, kAncho, 1, p.linea);
    int y = princ ? kListaY : kCabecera;
    l.recorta(y, kPieY);
    const auto elige = [&](int h, bool s) { if (s) d.seleccion(y, h); };
    const auto dato = [&](const char* n, const char* val, bool s, bool mini = false) {
        const int h = mini ? kFilaMini : kFilaPagina; elige(h, s); d.filaPagina(y, h, n, s ? p.selTexto : p.texto, val, p.acento, 0); y += h; };
    const auto inter = [&](const char* n, bool on, bool s, bool bloq = false) {
        elige(kFilaMini, s); d.filaPagina(y, kFilaMini, n, s ? p.selTexto : bloq ? p.gris : p.texto, "", {}, 0, kDerecha0 - 58);
        d.interruptor(kDerecha0 - 44, y + kFilaMini / 2, on, bloq); y += kFilaMini; };
    const auto redon = [&](const char* n, const char* val, bool on, bool s) {
        elige(kFilaPagina, s); d.filaPagina(y, kFilaPagina, n, s ? p.selTexto : p.texto, val, p.acento, 0, kDerecha0 - 34);
        d.redondel(kDerecha0 - 22, y + kFilaPagina / 2, on, p.acento, s ? p.sel : p.fondo); y += kFilaPagina; };
    const auto barra = [&](const char* n, const char* val, float f, int pasos, bool s, bool ab) {
        elige(kDeslizador, s); d.deslizador(y, n, val, { 31, 386, y + 53, f, pasos, ab }, s); y += kDeslizador; };
    const auto sec = [&](const char* t, const char* val = "") { d.seccion(y, t, val, p.gris); y += kSeccion; };
    if (ini) {
        const bool sin = m == "sinjuego";
        if (sin) d.tarjeta(y + 14, "Sin juego abierto", false, { Dato{"SD libre","48.2 GB"}, Dato{"Memoria libre","4.3 MB"}, Dato{"Wi-Fi","Conectado"} });
        else d.tarjeta(y + 14, m == "vacio" ? "Un juego con un nombre larguísimo: Edición definitiva" : "Mario Kart 8 Deluxe", true, { Dato{"CPU","1020 MHz"}, Dato{"GPU","460 MHz"}, Dato{"RAM","1600 MHz"} });
        y += 126;
        const std::string ab = std::string("L + ") + kAbajo;
        struct F { const char *n, *d, *v; bool f; }; 
        static const F f[] = { {"Status Monitor","FPS, temperatura y batería","1.4.3+r2",true},{"FPSLocker","Límite de FPS","4.2.1",true},{"EdiZon","Trucos para juegos","1.0.14",false},
            {"emuiibo","Amiibo virtuales","1.1.2",false},{"Horizon OC","Velocidad de la consola","2.0.0",false},{"Un overlay de nombre larguísimo","","v10.20.30-beta",false},{"QuickNTP","Pone la hora correcta","1.6.0",false} };
        if (m == "vacio") d.aviso(y, "No hay nada instalado", "Copia tus overlays en la carpeta", "/switch/.overlays de la tarjeta SD.");
        else for (int i = 0; i < 7; ++i, y += kFila) d.fila(y, f[i].n, f[i].d, f[i].v, i == 1 ? ab : "", f[i].f, i == 0, false, 0, 0, 0, fij && i < 3);
        d.difumina();
    } else if (m == "paquetes") {
        y += 10; d.fila(y, "OQB Updater", "", "1.2.0", "", false, true, false); y += kFila; d.fila(y, "Controles", "Brillo, volumen, apagar y más", "", "", false, false, false);
    } else if (m == "controles") {
        sec("Pantalla y sonido"); barra("Brillo", "80 %", .8f, 0, true, false); barra("Volumen", "60 %", .6f, 0, false, false);
        d.filaPagina(y, kFilaPagina, "Modo avión", p.texto, "", {}, 0, kDerecha0 - 58); d.interruptor(kDerecha0 - 44, y + kFilaPagina / 2, false, false); y += kFilaPagina;
        sec("Energía"); dato("Reposo", "", false);
        d.filaPagina(y, kFilaPagina, kFino ? "Reiniciar" : "Reiniciar en…", p.texto, kFino ? "" : "Hekate y más", p.gris, 0); y += kFilaPagina;
        d.filaPagina(y, kFilaPagina, "Apagar", p.texto, "Mantén A", p.gris, 0); y += kFilaPagina;
    } else if (m == "tema") {
        sec("Theme"); redon("default", "", false, false); redon("Verde OQB", "", true, true); redon("Ambar", "", false, false); redon("es", "Español", false, false);
        sec("Widget Settings"); inter("Clock", true, false); inter("SOC Temperature", false, false); inter("Dynamic Logo", true, false, true); inter("Backdrop", true, true);
    } else if (m == "barras") {
        sec("System RAM", "4.31 MB Free"); barra("Overlay Memory", "6 MB", .33f, 4, true, true); barra("Transparency", "12", .8f, 16, false, false); barra("Brillo de fondo", "0", 0, 0, true, false);
        d.redondo(24, y + 10, 400, 130, 14, p.panel);
    } else {
        sec("Comandos"); dato("Un comando con un nombre muy pero muy largo", "listo", true); dato("Reiniciar", "", false, true); dato("Volver", "Un valor también bastante largo de leer", false); inter("Modo avión", false, false);
    }
    l.suelta();
    std::vector<Boton> b{ {'A', ini ? "Abrir" : m == "controles" ? "Ajustar" : "Elegir"}, {'B', princ ? "Cerrar" : "Volver"} };
    if (fij || m == "inicio" || m == "sinjuego" || m == "paquetes") b.push_back({'Y', "Opciones"}); if (m == "tema") b.push_back({kDerecha, "Settings"});
    d.pie(b);
    }
    FILE* o = std::fopen(v[2], "wb"); for (int j = 0; j < kH; ++j) for (int i = 0; i < kW; ++i) { const auto& c = l.f[j][i]; const unsigned char k[3] = { (unsigned char)(c.r * 17), (unsigned char)(c.g * 17), (unsigned char)(c.b * 17) }; std::fwrite(k, 1, 3, o); } std::fclose(o);
}
