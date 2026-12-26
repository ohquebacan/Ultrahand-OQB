// Dibuja las páginas en el ordenador con el mismo código que la consola.
// Uso: pantallas <tema.ini> <salida.rgb> <inicio|sinjuego|paquetes|controles|vacio|ajustes|tema|barras|paquete>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../lib/libultrahand/libtesla/include/stb_truetype.h"
#include "../../source/oqb_dibujo.hpp"
#include <cstdio>
#include <fstream>
#include <map>
using namespace oqb;
struct Lienzo {
    Tono f[kAlto][kAncho]; std::array<int, 4> z{0, kAlto, 0, kAncho}; std::vector<std::array<int, 4>> pila;
    static int m(int a, int b, int t) { return (a * (15 - t) + b * t + 7) / 15; }
    void pixel(int x, int y, Tono c, int a) {
        if (x < z[2] || x >= z[3] || y < z[0] || y >= z[1]) return;
        Tono& d = f[y][x]; d = { uint8_t(m(d.r,c.r,a)), uint8_t(m(d.g,c.g,a)), uint8_t(m(d.b,c.b,a)) };
    }
    void rect(int x, int y, int w, int h, Tono c) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) pixel(i, j, c, 15); }
    int otro(uint32_t, int px, int, int, Tono, bool) { return px / 2; }
    void recorta(int a, int b, int c = 0, int d = kAncho) { pila.push_back(z); z = { std::max(a, z[0]), std::min(b, z[1]), std::max(c, z[2]), std::min(d, z[3]) }; }
    void suelta() { z = pila.back(); pila.pop_back(); }
};
int main(int, char** v) {
    std::map<std::string, std::string> t; std::ifstream in(v[1]); std::string s;
    while (std::getline(in, s)) if (auto i = s.find('='); i != s.npos) t[s.substr(0, i)] = s.substr(i + 1);
    auto q = [&](const char* k) { const int n = std::stoi(t.at(k), nullptr, 16); return Tono{ uint8_t(n >> 20 & 15), uint8_t(n >> 12 & 15), uint8_t(n >> 4 & 15) }; };
    const Paleta p{ q("bg_color"), q("table_bg_color"), q("separator_color"), q("header_text_color"), q("trackbar_full_color"), q("logo_color_2"),
        q("selection_bg_color"), q("selection_text_color"), q("text_color"), q("banner_version_text_color"), q("bottom_button_color"), q("trackbar_empty_color") };
    static Lienzo l; l.rect(0, 0, kAncho, kAlto, p.fondo);
    Dibujo d(l, p); const std::string m = v[3];
    const bool ini = m == "inicio" || m == "sinjuego" || m == "vacio", princ = ini || m == "paquetes" || m == "controles" || m == "ajustes";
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
        else for (int i = 0; i < 7; ++i, y += kFila) d.fila(y, f[i].n, f[i].d, f[i].v, i == 1 ? ab : "", f[i].f, i == 0, false);
        d.difumina();
    } else if (m == "paquetes") {
        y += 10; d.fila(y, "OQB Updater", "", "1.2.0", "", false, true, false); y += kFila; d.fila(y, "Controles", "Brillo, volumen, apagar y más", "", "", false, false, false);
    } else if (m == "controles") {
        sec("Pantalla y sonido"); barra("Brillo", "80 %", .8f, 0, true, false); barra("Volumen", "60 %", .6f, 0, false, false);
        d.filaPagina(y, kFilaPagina, "Modo avión", p.texto, "", {}, 0, kDerecha0 - 58); d.interruptor(kDerecha0 - 44, y + kFilaPagina / 2, false, false); y += kFilaPagina;
        sec("Energía"); dato("Reposo", "", false);
        d.filaPagina(y, kFilaPagina, "Reiniciar en…", p.texto, "Hekate y más", p.gris, 0); y += kFilaPagina;
        d.filaPagina(y, kFilaPagina, "Apagar", p.texto, "Mantén A", p.gris, 0); y += kFilaPagina;
    } else if (m == "ajustes") {
        sec("Main Settings"); dato("Key Combo", "ZL+ZR+DOWN", true); dato("Language", "en", false); dato("Notifications", "", false); dato("System", "", false); dato("Software Update", "", false);
        sec("UI Settings"); dato("Theme", "Verde OQB", false); dato("Sounds", "", false); d.difumina();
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
    std::vector<Boton> b{ {'A', ini ? "Abrir" : m == "controles" ? "Ajustar" : "Elegir"}, {'B', princ && m != "ajustes" ? "Cerrar" : "Volver"} };
    if (m == "inicio" || m == "sinjuego" || m == "paquetes") b.push_back({'Y', "Opciones"}); if (m == "tema") b.push_back({kDerecha, "Settings"});
    d.pie(b);
    FILE* o = std::fopen(v[2], "wb"); for (auto& r : l.f) for (auto& c : r) { const unsigned char k[3] = { (unsigned char)(c.r * 17), (unsigned char)(c.g * 17), (unsigned char)(c.b * 17) }; std::fwrite(k, 1, 3, o); } std::fclose(o);
}
