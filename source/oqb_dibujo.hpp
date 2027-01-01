/********************************************************************************
 * oqb_dibujo.hpp - Diseño OQB para Ultrahand: letras, formas y piezas de pantalla
 *
 *   No depende de libtesla: dibuja sobre un "lienzo" (parámetro L) que solo sabe
 *   pintar rectángulos y píxeles. Así el mismo código corre en la consola
 *   (oqb_menu.hpp) y en el ordenador (herramientas/prueba), donde se compara con
 *   el diseño aprobado antes de subir nada.
 *
 *  Licensed under GPLv2
 *  Copyright (c) 2026 OH! QUÉ BACÁN
 *  Parte de una versión modificada de Ultrahand Overlay, de ppkantorski
 *  (https://github.com/ppkantorski/Ultrahand-Overlay)
 ********************************************************************************/
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include "oqb_fuentes.hpp"

namespace oqb {

struct Tono { uint8_t r = 0, g = 0, b = 0; };   // 4 bits por canal, como la pantalla del overlay

struct Paleta {
    Tono fondo, panel, linea, acento, acento2, marca, sel, selTexto, texto, gris, boton, vacio;
};

enum class Letra : uint8_t { Media, Negrita, Mono };

// ---- Medidas del diseño (píxeles reales, pantalla de 448 x 720) --------------------------
inline constexpr int kAncho = 448, kAlto = 720;
inline constexpr int kTitulo = 42;                       // letra del título
inline constexpr int kCabecera = 78, kPestanas = 42, kPie = 66;
inline constexpr int kListaY = kCabecera + kPestanas, kPieY = kAlto - kPie;
inline constexpr int kX0 = 14, kX1 = kAncho - 14;         // márgenes del contenido
inline constexpr int kFila = 68, kSeccion = 44;          // Overlays y Paquetes
inline constexpr int kFilaPagina = 56, kFilaMini = 48, kDeslizador = 78;  // Ajustes, Opciones y paquetes
inline constexpr int kDeslizadorLinea = 100, kFilaTabla = 26;   // con una línea que lo explica; una fila de datos
inline constexpr int kDerecha0 = 417;                    // donde acaba lo que va a la derecha
inline constexpr int kTarjeta = 100;                         // tarjeta del juego abierto

// Flechas dentro de un texto de atajo
inline constexpr char kArriba = '\x01', kAbajo = '\x02', kIzquierda = '\x03', kDerecha = '\x04';

struct Glifo { std::vector<uint8_t> bmp; int w = 0, h = 0, x = 0, y = 0; };

class Letras {
public:
    static Letras& get() { static Letras l; return l; }
    static bool tiene(Letra l, uint32_t cp) { return stbtt_FindGlyphIndex(&get().m_f[int(l)], int(cp)) != 0; }
    static float escala(Letra l, int px) { return stbtt_ScaleForMappingEmToPixels(&get().m_f[int(l)], float(px)); }

    static float avance(Letra l, int px, uint32_t cp, uint32_t sig) {
        const auto* f = &get().m_f[int(l)];
        int a = 0, s = 0;
        stbtt_GetCodepointHMetrics(f, int(cp), &a, &s);
        if (sig && l != Letra::Mono) a += stbtt_GetCodepointKernAdvance(f, int(cp), int(sig));
        return a * escala(l, px);
    }
    // Línea base para que el texto quede centrado en cy (como lo centra una página web)
    static int base(Letra l, int px, float cy) {
        int as = 0, de = 0, gap = 0;
        stbtt_GetFontVMetrics(&get().m_f[int(l)], &as, &de, &gap);
        const float e = escala(l, px);
        return int(std::floor(cy + (std::round(as * e) - std::round(-de * e)) * .5f + .25f));
    }
    // medio: el glifo se dibuja medio píxel a la derecha (reparte mejor el espacio)
    static const Glifo& glifo(Letra l, int px, uint32_t cp, bool medio, bool fino = false) {
        auto& self = get();
        const uint64_t k = uint64_t(fino) << 48 | uint64_t(l) << 40 | uint64_t(px) << 32 | uint64_t(cp) << 1 | uint64_t(medio);
        const auto it = self.m_c.find(k);
        if (it != self.m_c.end()) return it->second;
        if (self.m_c.size() > 500) self.m_c.clear();
        Glifo g;
        const float e = escala(l, px) * (fino ? 1.5f : 1.f);
        if (uint8_t* b = stbtt_GetCodepointBitmapSubpixel(&self.m_f[int(l)], e, e, medio ? .5f : 0.f, 0.f, int(cp), &g.w, &g.h, &g.x, &g.y)) {
            g.bmp.assign(b, b + g.w * g.h);
            stbtt_FreeBitmap(b, nullptr);
        }
        return self.m_c.emplace(k, std::move(g)).first->second;
    }
private:
    Letras() {
        const unsigned char* d[3] = { fuentes::media, fuentes::negrita, fuentes::mono };
        for (int i = 0; i < 3; ++i) stbtt_InitFont(&m_f[i], d[i], 0);
    }
    stbtt_fontinfo m_f[3];
    std::unordered_map<uint64_t, Glifo> m_c;
};

inline uint32_t siguiente(std::string_view s, size_t& i) {
    const auto c = [&](size_t k) -> uint32_t { return k < s.size() ? uint8_t(s[k]) : 0u; };
    const uint32_t a = c(i);
    if (a < 0x80)           { i += 1; return a; }
    if ((a & 0xE0) == 0xC0) { const uint32_t v = (a & 0x1F) << 6 | (c(i+1) & 0x3F); i += 2; return v; }
    if ((a & 0xF0) == 0xE0) { const uint32_t v = (a & 0x0F) << 12 | (c(i+1) & 0x3F) << 6 | (c(i+2) & 0x3F); i += 3; return v; }
    if ((a & 0xF8) == 0xF0) { const uint32_t v = (a & 0x07) << 18 | (c(i+1) & 0x3F) << 12 | (c(i+2) & 0x3F) << 6 | (c(i+3) & 0x3F); i += 4; return v; }
    i += 1;
    return '?';
}

struct Dato { std::string nombre, valor; };
struct Boton { char tecla; std::string texto; int x0 = 0, x1 = 0; };   // x0..x1: zona que se puede tocar

/* El lienzo L da:
 *   void rect(int x, int y, int w, int h, Tono c)
 *   void pixel(int x, int y, Tono c, int a)                      a: 0-15
 *   void recorta(int y0, int y1, int x0, int x1), void suelta()  solo pinta ahí dentro
 *   int  otro(uint32_t cp, int px, int x, int base, Tono c, bool pinta)
 *        una letra que las nuestras no tienen (chino, iconos...); devuelve su ancho
 *   bool fino()              si dibuja a 1,5 veces el tamaño (Switch 2)
 *   int  fx(int), fy(int)    esa posición en píxeles de verdad
 *   auto real()              mientras vive, rect y pixel reciben píxeles de verdad         */
template <class L> class Dibujo {
public:
    Dibujo(L& l, const Paleta& p) : l(l), p(p) {}

    // ---- Texto -------------------------------------------------------------------------
    float mide(Letra t, int px, std::string_view s, float junta = 0) { return pasa(t, px, 0, 0, s, {}, junta, false); }

    float texto(Letra t, int px, float x, float cy, std::string_view s, Tono c, float maximo = 0, float junta = 0) {
        const int base = Letras::base(t, px, cy);
        if (maximo > 0 && mide(t, px, s, junta) > maximo) {
            const float puntos = mide(t, px, "…");
            float a = 0;
            size_t i = 0, corte = 0;
            while (i < s.size()) {
                size_t j = i;
                const uint32_t cp = siguiente(s, j);
                size_t k = j;
                a += ancho(t, px, cp, k < s.size() ? siguiente(s, k) : 0) + junta;
                if (a + puntos > maximo) break;
                i = corte = j;
            }
            while (corte && s[corte - 1] == ' ') --corte;
            std::string r(s.substr(0, corte));
            r += "…";
            return pasa(t, px, x, base, r, c, junta, true);
        }
        return pasa(t, px, x, base, s, c, junta, true);
    }

    // Como texto(), pero si no cabe y la fila está elegida (t: segundos que lleva), se desliza
    void corre(Letra f, int px, float x, float cy, std::string_view s, Tono c, float maximo, float t) {
        const float w = mide(f, px, s);
        if (w <= maximo || t <= 0) { texto(f, px, x, cy, s, c, maximo); return; }
        constexpr float pausa = 1.5f, vel = 70, hueco = 40;
        const float vuelta = w + hueco, ciclo = std::fmod(t, pausa + vuelta / vel);
        const float d = std::round(std::max(0.f, ciclo - pausa) * vel);
        l.recorta(0, kAlto, int(x), int(x + maximo));
        texto(f, px, x - d, cy, s, c);
        texto(f, px, x - d + vuelta, cy, s, c);
        l.suelta();
    }
    void textoBase(Letra t, int px, float x, int base, std::string_view s, Tono c) { pasa(t, px, x, base, s, c, 0, true); }

    // ---- Formas ------------------------------------------------------------------------
    void redondo(int x, int y, int w, int h, int r, Tono c) {
        if (w <= 0 || h <= 0) return;
        const bool fino = l.fino();
        if (fino) {
            const int x1 = l.fx(x + w), y1 = l.fy(y + h);
            x = l.fx(x); y = l.fy(y); w = x1 - x; h = y1 - y; r = (r * 3 + 1) / 2;
        }
        [[maybe_unused]] const auto real = l.real();
        r = std::min({r, w / 2, h / 2});
        if (h > 2 * r) l.rect(x, y + r, w, h - 2 * r, c);
        for (int f = 0; f < r; ++f) {
            if (w > 2 * r) { l.rect(x + r, y + f, w - 2 * r, 1, c); l.rect(x + r, y + h - 1 - f, w - 2 * r, 1, c); }
            for (int k = 0; k < r; ++k) {
                int n = 0;                                    // 4 x 4 muestras por píxel
                for (int sy = 0; sy < 4; ++sy) for (int sx = 0; sx < 4; ++sx) {
                    const float dx = r - (k + (sx + .5f) * .25f), dy = r - (f + (sy + .5f) * .25f);
                    n += dx * dx + dy * dy <= float(r * r);
                }
                const int a = (n * 15 + 8) / 16;
                if (!a) continue;
                l.pixel(x + k, y + f, c, a);                 l.pixel(x + w - 1 - k, y + f, c, a);
                l.pixel(x + k, y + h - 1 - f, c, a);         l.pixel(x + w - 1 - k, y + h - 1 - f, c, a);
            }
        }
    }
    // Una figura de 16 x 16 (24 x 24 con el dibujo fino); dentro(u, v) dice si ese punto es suyo
    template <int N, class F> static std::array<uint8_t, N * N> figura(F dentro) {
        std::array<uint8_t, N * N> r{};
        for (int k = 0; k < N * N; ++k) {
            int n = 0;
            for (int s = 0; s < 16; ++s) n += dentro(((k % N) + ((s & 3) + .5f) * .25f) * 16 / N, ((k / N) + ((s >> 2) + .5f) * .25f) * 16 / N);
            r[k] = uint8_t((n * 15 + 8) / 16);
        }
        return r;
    }
    template <size_t T> void ponFigura(int N, int x, int cy, const std::array<uint8_t, T>& m, Tono c) {
        const int y = l.fino() ? l.fy(cy - 8) : cy - 8;
        if (l.fino()) x = l.fx(x);
        [[maybe_unused]] const auto real = l.real();
        for (int k = 0; k < int(T); ++k) if (m[k]) l.pixel(x + k % N, y + k / N, c, m[k]);
    }
    static bool enEstrella(float u, float v) {
        static const auto p = [] {
            std::array<std::array<float, 10>, 2> r{};
            for (int i = 0; i < 10; ++i) {
                const float a = i * 3.14159265f / 5 - 3.14159265f / 2, d = i & 1 ? 3.6f : 8.f;
                r[0][i] = 8 + d * std::cos(a); r[1][i] = 8.6f + d * std::sin(a);
            }
            return r;
        }();
        const auto& [px, py] = p;
        bool dentro = false;
        for (int i = 0, j = 9; i < 10; j = i++)
            if ((py[i] > v) != (py[j] > v) && u < (px[j] - px[i]) * (v - py[i]) / (py[j] - py[i]) + px[i]) dentro = !dentro;
        return dentro;
    }
    static bool enChincheta(float x, float v) {
        const float u = std::fabs(x - 8);
        return (v >= .5f && v < 2.8f && u < 4.6f) || (v >= 2.8f && v < 7 && u < 3) ||
               (v >= 7 && v < 10 && u < 3 + (v - 7) * .95f) || (v >= 10 && v < 15.6f && u < 1);
    }
    void estrella(int x, int cy, Tono c) {                    // favorito
        if (l.fino()) { static const auto m = figura<24>(enEstrella); ponFigura(24, x, cy, m, c); }
        else          { static const auto m = figura<16>(enEstrella); ponFigura(16, x, cy, m, c); }
    }
    void chincheta(int x, int cy, Tono c) {                   // fijado en el juego abierto
        if (l.fino()) { static const auto m = figura<24>(enChincheta); ponFigura(24, x, cy, m, c); }
        else          { static const auto m = figura<16>(enChincheta); ponFigura(16, x, cy, m, c); }
    }
    void flecha(int x, int cy, char d, Tono c) {              // triángulo de 10 x 8
        if (l.fino()) {                                       // el mismo, de 15 x 14
            const int X = l.fx(x), Y = l.fy(cy) - 7;
            [[maybe_unused]] const auto real = l.real();
            for (int i = 0; i < 7; ++i) {
                if (d == kAbajo)          l.rect(X + i, Y + i * 2, 15 - 2 * i, 2, c);
                else if (d == kArriba)    l.rect(X + i, Y + 12 - i * 2, 15 - 2 * i, 2, c);
                else if (d == kDerecha)   l.rect(X + 1 + i * 2, Y + i, 2, 15 - 2 * i, c);
                else                      l.rect(X + 13 - i * 2, Y + i, 2, 15 - 2 * i, c);
            }
            return;
        }
        for (int i = 0; i < 5; ++i) {
            if (d == kAbajo)          l.rect(x + i, cy - 4 + i * 2, 10 - 2 * i, 2, c);
            else if (d == kArriba)    l.rect(x + i, cy + 4 - i * 2, 10 - 2 * i, 2, c);
            else if (d == kDerecha)   l.rect(x + 1 + i * 2, cy - 5 + i, 2, 10 - 2 * i, c);
            else                      l.rect(x + 7 - i * 2, cy - 5 + i, 2, 10 - 2 * i, c);
        }
    }

    // ---- Piezas ------------------------------------------------------------------------
    void cabecera(const std::string& temp, const std::string& bat, const std::string& hora, bool tocada = false) {
        constexpr float cy = 42;
        if (tocada) redondo(12, 11, 216, 60, 14, p.panel);
        const float x = 23 + texto(Letra::Negrita, kTitulo, 23, cy, "Ultra", p.texto, 0, -1.f);
        texto(Letra::Negrita, kTitulo, x, cy, "hand", p.marca, 0, -1.f);
        estado(temp, bat, hora);
    }

    // Cabecera de un paquete: su nombre y, debajo, su versión
    void titulo(const std::string& t, const std::string& sub, float seg, int derecha = kAncho - 24) {
        const float maximo = derecha - 24;
        if (sub.empty()) { corre(Letra::Negrita, 28, 24, 42, t, p.texto, maximo, seg); return; }
        corre(Letra::Negrita, 28, 24, 32, t, p.texto, maximo, seg);
        corre(Letra::Media, 17, 24, 59, sub, p.gris, maximo, seg);
    }
    // Temperatura, batería y hora; devuelve dónde empiezan
    int estado(const std::string& temp, const std::string& bat, const std::string& hora) {
        constexpr float cy = 42;
        float d = kAncho - 24;
        const auto dato = [&](const std::string& s, Tono c) {
            if (s.empty()) return;
            d -= mide(Letra::Mono, 17, s);
            texto(Letra::Mono, 17, d, cy, s, c);
            d -= 13;
        };
        dato(hora, p.texto); dato(bat, p.gris); dato(temp, p.gris);
        return int(d);
    }

    // Devuelve en zonas[i] dónde empieza y acaba cada pestaña (para el toque)
    void pestanas(const std::string (&n)[3], int activa, int (&zonas)[3][2]) {
        l.rect(0, kListaY - 1, kAncho, 1, p.linea);
        float x = 24;
        for (int i = 0; i < 3; ++i) {
            const float w = texto(Letra::Media, 22, x, kCabecera + 17, n[i], i == activa ? p.texto : p.gris);
            if (i == activa) l.rect(int(x), kListaY - 4, int(std::round(w)), 4, p.acento);
            zonas[i][0] = int(x) - 14; zonas[i][1] = int(x + w) + 14;
            x += w + 28;
        }
    }

    void seccion(int y, const std::string& t, const std::string& valor = {}, Tono cv = {}) {
        float fin = 424;
        if (!valor.empty()) {
            const float w = std::min(mide(Letra::Media, 18, valor), 190.f);
            texto(Letra::Media, 18, fin - w, y + 25, valor, cv, 190);
            fin -= w + 12;
        }
        const float w = texto(Letra::Negrita, 18, 24, y + 25, t, p.acento, fin - 24 - (valor.empty() ? 40 : 0));
        const int x = int(std::round(24 + w)) + 12;
        if (x < fin) l.rect(x, y + 25, int(fin) - x, 1, p.linea);
    }

    void seleccion(int y, int h, int dx = 0, int dy = 0) {
        l.rect(kX0 + dx, y + dy, kX1 - kX0, h, p.sel);
        l.rect(kX0 + dx, y + dy, 5, h, p.acento);
    }

    // Un overlay o paquete: nombre (con chincheta si está fijado en el juego abierto y estrella
    // si es favorito) y descripción debajo; a la derecha su versión y, si tiene, el atajo.
    void fila(int y, const std::string& nombre, const std::string& desc, const std::string& version, const std::string& atajo,
              bool favorita, bool sel, bool apagada, float seg = 0, int dx = 0, int dy = 0, bool fijada = false) {
        if (sel) seleccion(y, kFila, dx, dy);
        float d = kDerecha0;
        if (!version.empty()) {
            const float w = std::min(mide(Letra::Mono, 17, version), 140.f);
            corre(Letra::Mono, 17, d - w, y + 34, version, p.gris, 140, seg);
            d -= w + 12;
        }
        if (!atajo.empty()) d = pastilla(d, y, atajo);
        const float cy = desc.empty() ? y + 34 : y + 22.f, maximo = d - 31 - 24 * (favorita + fijada);
        corre(Letra::Media, 24, 31, cy, nombre, sel ? p.selTexto : apagada ? p.gris : p.texto, maximo, seg);
        int marca = favorita || fijada ? int(31 + std::min(mide(Letra::Media, 24, nombre), maximo)) + 8 : 0;
        if (fijada) { chincheta(marca, int(cy), p.acento); marca += 24; }
        if (favorita) estrella(marca, int(cy), p.acento);
        if (!desc.empty()) corre(Letra::Media, 18, 31, y + 49.f, desc, p.gris, d - 31, seg);
    }

    // ---- Ajustes, Opciones y paquetes ------------------------------------------------------
    // Fila de una línea: nombre y, a la derecha, su valor. fin: dónde acaba el sitio libre.
    void filaPagina(int y, int h, const std::string& nombre, Tono cn, const std::string& valor, Tono cv, float seg, int fin = kDerecha0) {
        const int px = h < 52 ? 21 : 23;
        const float cy = y + h * .5f;
        float maximo = fin - 31;
        if (!valor.empty()) {
            // El valor cede sitio al nombre solo si es muy largo
            const float w = std::min(mide(Letra::Media, px, valor), std::max(150.f, maximo - 14 - mide(Letra::Media, px, nombre)));
            corre(Letra::Media, px, fin - w, cy, valor, cv, w + .5f, seg);
            maximo -= w + 14;
        }
        corre(Letra::Media, px, 31, cy, nombre, cn, maximo, seg);
    }
    // Fila de Ajustes con su explicación debajo (kFila px de alto); a la derecha su valor o su atajo
    void filaExplicada(int y, const std::string& nombre, Tono cn, const std::string& linea, const std::string& valor, Tono cv,
                       const std::string& atajo, float seg, float fin = kDerecha0) {
        if (!atajo.empty()) fin = pastilla(fin, y, atajo);
        else if (!valor.empty()) {
            const float w = std::min(mide(Letra::Media, 21, valor), std::max(150.f, fin - 45 - mide(Letra::Media, 23, nombre)));
            corre(Letra::Media, 21, fin - w, y + 34, valor, cv, w + .5f, seg);
            fin -= w + 14;
        }
        corre(Letra::Media, 23, 31, y + 22, nombre, cn, fin - 31, seg);
        corre(Letra::Media, 18, 31, y + 49, linea, p.gris, fin - 31, seg);
    }
    // Tarjeta de datos: nombre y valor, una fila cada uno; ocupa altoTabla(n)
    static constexpr int altoTabla(int n) { return n * kFilaTabla + 32; }
    void tabla(int y, const std::vector<Dato>& filas, float seg = 0) {
        redondo(24, y + 4, 400, int(filas.size()) * kFilaTabla + 20, 14, p.panel);
        for (size_t i = 0; i < filas.size(); ++i) {
            const int cy = y + 27 + int(i) * kFilaTabla;
            corre(Letra::Media, 17, 40, cy, filas[i].nombre, p.gris, 138, seg);
            corre(Letra::Media, 17, 184, cy, filas[i].valor, p.texto, 226, seg);
        }
    }
    static constexpr int kInterruptor = 44;
    void interruptor(int x, int cy, float v, bool bloqueado) {   // v: 0 apagado, 1 encendido
        redondo(x, cy - 12, kInterruptor, 24, 12, bloqueado ? p.vacio : mezcla(p.vacio, p.acento2, v));
        redondo(x + 3 + int(std::round(20 * v)), cy - 9, 18, 18, 9, bloqueado ? p.gris : p.texto);
    }
    // Redondel de elegir uno: vacío, o lleno del color c
    void redondel(int x, int cy, bool lleno, Tono c, Tono detras) {
        redondo(x, cy - 11, 22, 22, 11, lleno ? c : p.gris);
        if (lleno) redondo(x + 7, cy - 4, 8, 8, 4, detras);
        else       redondo(x + 2, cy - 9, 18, 18, 9, detras);
    }
    struct Barra { int x, w, cy; float v; int pasos; bool abierta; };   // v: 0 a 1; pasos: marcas (0, ninguna)
    void deslizador(int y, const std::string& nombre, const std::string& valor, const Barra& b, bool sel, const std::string& linea = {}) {
        if (!linea.empty()) texto(Letra::Media, 18, 31, y + 50, linea, p.gris, 386);
        if (!nombre.empty()) {
            const float w = std::min(mide(Letra::Media, 21, valor), 200.f);
            texto(Letra::Media, 21, kDerecha0 - w, y + 25, valor, sel ? p.selTexto : p.acento, 200);
            texto(Letra::Media, 21, 31, y + 25, nombre, sel ? p.selTexto : p.texto, kDerecha0 - 31 - w - 14);
        }
        const int lleno = int(std::round(b.w * std::clamp(b.v, 0.f, 1.f)));
        redondo(b.x, b.cy - 4, b.w, 8, 4, p.vacio);
        if (lleno > 0) redondo(b.x, b.cy - 4, std::max(lleno, 8), 8, 4, p.acento2);
        if (b.pasos > 2 && b.pasos <= 24)
            for (int i = 1; i < b.pasos - 1; ++i) l.rect(b.x + b.w * i / (b.pasos - 1) - 1, b.cy - 4, 2, 8, sel ? p.sel : p.fondo);
        const int r = b.abierta ? 11 : 9;
        redondo(std::clamp(b.x + lleno - r, b.x, b.x + b.w - 2 * r), b.cy - r, 2 * r, 2 * r, r, b.abierta ? p.texto : p.gris);
    }
    static Tono mezcla(Tono a, Tono b, float v) {
        const auto m = [v](int x, int z) { return uint8_t(std::lround(x + (z - x) * v)); };
        return { m(a.r, b.r), m(a.g, b.g), m(a.b, b.b) };
    }

    // Tarjeta del juego abierto (kTarjeta px de alto): su nombre y tres datos
    void tarjeta(int y, const std::string& titulo, bool hay, const std::array<Dato, 3>& datos) {
        redondo(kX0, y, kX1 - kX0, kTarjeta, 14, p.panel);
        texto(Letra::Media, 22, 28, y + 24, titulo, hay ? p.texto : p.gris, 392);
        for (int i = 0; i < 3; ++i) {
            const int x = 28 + i * 138, w = i < 2 ? 130 : 116;
            texto(Letra::Media, 17, x, y + 55, datos[i].nombre, p.gris, w);
            texto(Letra::Media, 21, x, y + 79, datos[i].valor, p.acento, w);
        }
    }

    void aviso(int y, const std::string& titulo, const std::string& a, const std::string& b) {
        texto(Letra::Media, 23, 31, y + 26, titulo, p.texto, 386);
        texto(Letra::Media, 18, 31, y + 57, a, p.gris, 386);
        texto(Letra::Media, 18, 31, y + 81, b, p.gris, 386);
    }

    // Tarjeta con unas líneas de texto, la primera más clara; ocupa altoNota(n)
    static constexpr int altoNota(int n) { return n * 26 + 40; }
    void nota(int y, const std::vector<std::string>& lineas) {
        redondo(24, y + 12, 400, int(lineas.size()) * 26 + 22, 14, p.panel);
        for (size_t i = 0; i < lineas.size(); ++i) texto(Letra::Media, 18, 40, y + 36 + int(i) * 26, lineas[i], i ? p.gris : p.texto, 368);
    }

    void difumina() {                                        // lo que sigue por debajo del pie
        const bool fino = l.fino();
        const int n = fino ? 66 : 44, w = fino ? kAncho * 3 / 2 : kAncho, y = fino ? l.fy(kPieY - 44) : kPieY - 44;
        [[maybe_unused]] const auto real = l.real();
        for (int i = 0; i < n; ++i) {
            const int a = (i * 15 + n / 2) / n;
            if (a) for (int x = 0; x < w; ++x) l.pixel(x, y + i, p.fondo, a);
        }
    }

    void pie(std::vector<Boton>& bs, char tocado = 0) {
        l.rect(0, kPieY, kAncho, 1, p.linea);
        constexpr float cy = kPieY + 33.5f;
        float x = 24;
        for (auto& b : bs) {
            const float w = 34 + mide(Letra::Media, 20, b.texto);
            b.x0 = int(x) - 11; b.x1 = int(x + w) + 11;
            if (b.tecla == tocado) redondo(b.x0 + 2, kPieY + 12, b.x1 - b.x0 - 4, 43, 14, p.panel);
            redondo(int(std::round(x)), kPieY + 20, 26, 26, 13, p.boton);
            const std::string t(1, b.tecla);
            if (b.tecla <= kDerecha) flecha(int(std::round(x)) + 8, kPieY + 33, b.tecla, Tono{});
            else texto(Letra::Negrita, 16, std::round(x) + 13 - mide(Letra::Negrita, 16, t) * .5f, cy, t, Tono{});
            texto(Letra::Media, 20, x + 34, cy, b.texto, p.texto);
            x += w + 22;
        }
    }

private:
    L& l;
    const Paleta& p;

    // De 0-255 a 0-15, algo más llena en los bordes: sobre fondo oscuro la letra clara
    // se ve más fina de lo que es.
    static int cobertura(uint8_t v) {
        static const auto t = [] {
            std::array<uint8_t, 256> r{};
            for (int i = 0; i < 256; ++i) r[i] = uint8_t(std::pow(i / 255.f, .6f) * 15 + .5f);
            return r;
        }();
        return t[v];
    }

    float ancho(Letra t, int px, uint32_t cp, uint32_t sig) {
        return Letras::tiene(t, cp) ? Letras::avance(t, px, cp, sig) : float(l.otro(cp, px, 0, 0, {}, false));
    }
    float pasa(Letra t, int px, float x, int base, std::string_view s, Tono c, float junta, bool pinta) {
        const float x0 = x;
        for (size_t i = 0; i < s.size();) {
            const uint32_t cp = siguiente(s, i);
            size_t j = i;
            const uint32_t sig = i < s.size() ? siguiente(s, j) : 0;
            if (pinta && cp > 32) {
                if (Letras::tiene(t, cp)) {
                    const bool fino = l.fino();
                    const int dos = int(std::floor(x * (fino ? 3 : 2) + .5f));     // posición en medios píxeles
                    const Glifo& g = Letras::glifo(t, px, cp, dos & 1, fino);
                    const int gx = (dos >> 1) + g.x, gy = (fino ? l.fy(base) : base) + g.y;
                    [[maybe_unused]] const auto real = l.real();
                    const uint8_t* b = g.bmp.data();
                    for (int yy = 0; yy < g.h; ++yy) for (int xx = 0; xx < g.w; ++xx, ++b)
                        if (const int a = cobertura(*b)) l.pixel(gx + xx, gy + yy, c, a);
                } else l.otro(cp, px, int(std::round(x)), base, c, true);
            }
            x += ancho(t, px, cp, sig) + junta;
        }
        return x - x0;
    }
    // Un atajo, acabado en d, en una fila de kFila px; devuelve dónde acaba el sitio que queda
    float pastilla(float d, int y, const std::string& atajo) {
        const int w = int(std::round(anchoAtajo(atajo))) + 22;
        d -= w;
        redondo(int(d), y + 19, w, 30, 15, p.linea);
        pintaAtajo(d + 11, y + 34, atajo);
        return d - 12;
    }
    float anchoAtajo(const std::string& s) {
        float w = 0;
        for (char ch : s) w += ch <= kDerecha ? 10 : ancho(Letra::Mono, 17, uint8_t(ch), 0);
        return w;
    }
    void pintaAtajo(float x, int cy, const std::string& s) {
        for (char ch : s) {
            if (ch <= kDerecha) { flecha(int(std::round(x)), cy, ch, p.texto); x += 10; }
            else x += texto(Letra::Mono, 17, x, cy, std::string_view(&ch, 1), p.texto);
        }
    }
};

}   // namespace oqb
