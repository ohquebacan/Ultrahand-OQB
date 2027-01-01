/********************************************************************************
 * oqb_piezas.hpp - Las piezas de libtesla (filas, interruptores, deslizadores,
 *   títulos y tablas) con el diseño OQB, y lo necesario para pintar en la pantalla
 *   del overlay. El dibujo está en oqb_dibujo.hpp; los colores, en el tema activo.
 *
 *  Licensed under GPLv2
 *  Copyright (c) 2026 OH! QUÉ BACÁN
 *  Parte de una versión modificada de Ultrahand Overlay, de ppkantorski
 *  (https://github.com/ppkantorski/Ultrahand-Overlay)
 ********************************************************************************/
#pragma once
// Se incluye desde main.cpp, entre tesla.hpp y utils.hpp (que usa estas piezas)
#include <type_traits>
#include "oqb_dibujo.hpp"
#include "oqb_textos.hpp"

namespace oqb {

inline bool enEspanol = true;
inline bool sinPaquetes = false;      // la segunda pestaña es Controles en vez de Paquetes
inline int  pestanaPedida = -1;       // pestaña tocada con el dedo; la atienden MainMenu y Ajustes
inline bool opcionesPedidas = false;  // «Y Opciones» tocado con el dedo

// Ultrahand viene en inglés de fábrica: vale también que la consola esté en español
inline bool consolaEnEspanol() {
    static const bool es = [] {
        u64 codigo = 0;
        if (R_FAILED(setInitialize())) return false;
        const Result rc = setGetSystemLanguage(&codigo);
        setExit();
        return R_SUCCEEDED(rc) && (codigo & 0xFFFF) == ('e' | 's' << 8);
    }();
    return es;
}

inline const Textos& tx() { return textos(enEspanol); }
inline const char* linea(std::string_view clave) { return linea(clave, enEspanol); }

// Después de que la librería cargue el idioma: el español va dentro, sin depender de lang/es.json
inline void ponIdioma(std::string_view codigo) {
    enEspanol = codigo == "es";
    if (!enEspanol) return;
    static constexpr struct { std::string* var; const char* texto; } T[] = {
        #define ES(var, texto) { &ult::var, texto },
        #include "oqb_espanol.hpp"
        #undef ES
    };
    for (const auto& t : T) *t.var = t.texto;
}

// Los textos de un paquete, en el idioma elegido si trae su carpeta lang/
inline std::string traduce(const std::string& s) {
    std::shared_lock<std::shared_mutex> cerrojo(tsl::gfx::s_translationCacheMutex);
    const auto it = ult::translationCache.find(s);
    return it != ult::translationCache.end() ? it->second : s;
}

// El modelo de la consola, como lo conoce la gente
inline const char* modelo() {
#ifdef __SWITCH2__
    return "Switch 2";
#endif
    SetSysProductModel m = SetSysProductModel_Invalid;
    setsysGetProductModel(&m);
    switch (m) {
        case SetSysProductModel_Nx:   return "V1";
        case SetSysProductModel_Iowa: return "V2";
        case SetSysProductModel_Hoag: return "Lite";
        case SetSysProductModel_Aula: return "OLED";
        default:                      return "Switch";
    }
}

// "ZL+ZR+DDOWN" -> "ZL + ZR + ▼"
inline std::string atajo(const std::string& combo) {
    std::string r, t;
    const auto fin = [&] {
        if (t.empty()) return;
        if (!r.empty()) r += " + ";
        if (t == "DUP") r += kArriba;
        else if (t == "DDOWN") r += kAbajo;
        else if (t == "DLEFT") r += kIzquierda;
        else if (t == "DRIGHT") r += kDerecha;
        else if (t == "PLUS") r += "(+)";
        else if (t == "MINUS") r += "(-)";
        else r += t;
        t.clear();
    };
    for (char c : combo) {
        if (c == '+') fin();
        else if (c >= 'a' && c <= 'z') t += char(c - 32);
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) t += c;
    }
    fin();
    return r;
}
// Lo mismo, desde los iconos con que Ultrahand muestra un atajo
inline std::string atajoDeIconos(std::string s) {
    for (const auto& k : ult::KEYS_INFO)
        for (size_t i; (i = s.find(k.glyph)) != std::string::npos;) s.replace(i, std::strlen(k.glyph), k.name);
    return atajo(s);
}

inline const Paleta& paleta() {
    static Paleta p;
    const auto t = [](const tsl::Color& c) { return Tono{ uint8_t(c.r), uint8_t(c.g), uint8_t(c.b) }; };
    p = { t(tsl::defaultBackgroundColor), t(tsl::tableBGColor), t(tsl::separatorColor), t(tsl::headerTextColor),
          t(tsl::trackBarFullColor), t(tsl::logoColor2), t(tsl::selectionBGColor), t(tsl::selectedTextColor),
          t(tsl::defaultTextColor), t(tsl::bannerVersionTextColor), t(tsl::buttonColor), t(tsl::trackBarEmptyColor) };
    return p;
}

// Pinta sobre la pantalla del overlay, siempre dentro de [y0, y1)
class Lienzo {
public:
    Lienzo(tsl::gfx::Renderer* r, int a = 0, int b = kAlto) : r(r) {
        m_limite = ult::disableTransparency ? 15 : std::clamp(int(15 * tsl::gfx::Renderer::s_opacity), 0, 15);
        recorta(a, b);
    }
    ~Lienzo() { while (m_n) suelta(); }
    Lienzo(const Lienzo&) = delete;
    Lienzo& operator=(const Lienzo&) = delete;

    // Switch 2 dibuja a 1,5 veces el tamaño (672 x 1080) y las medidas siguen siendo las de 448 x 720.
    // fino(): si es así; fx, fy: esa posición en píxeles de verdad; mientras vive real(), rect y
    // pixel reciben píxeles de verdad, para que letras y curvas no salgan estiradas.
#if TSL_HIDPI
    using R = tsl::gfx::Renderer;
    static bool fino() { return R::scaleNow(); }
    static int fx(int x) { return R::hpx(x); }
    static int fy(int y) { return R::hpy(y); }
    struct Real {
        const bool si = fino();
        Real() { if (si) ++R::s_physDepth; }
        ~Real() { if (si) --R::s_physDepth; }
        Real(const Real&) = delete;
        Real& operator=(const Real&) = delete;
    };
    static Real real() { return Real(); }
    static int ancho() { return R::s_physDepth ? int(R::s_physW) : kAncho; }
    static int alto()  { return R::s_physDepth ? int(R::s_physH) : kAlto; }
#else
    static constexpr bool fino() { return false; }
    static constexpr int fx(int x) { return x; }
    static constexpr int fy(int y) { return y; }
    static constexpr int real() { return 0; }
    static constexpr int ancho() { return kAncho; }
    static constexpr int alto()  { return kAlto; }
#endif
    void rect(int x, int y, int w, int h, Tono c) { if (m_limite && y < alto() && y + h > 0) r->drawRect(x, y, w, h, tsl::Color(c.r, c.g, c.b, m_limite)); }
    void pixel(int x, int y, Tono c, int a) {
        if (x < 0 || x >= ancho() || y < 0 || y >= alto()) return;
        if (m_limite < 15) a = a * m_limite / 15;
        if (a > 0) r->setPixelBlendDst(x, y, tsl::Color(c.r, c.g, c.b, a));
    }
    int otro(uint32_t cp, int px, int x, int base, Tono c, bool pinta) {
        const auto g = tsl::gfx::FontManager::getOrCreateGlyph(cp, false, px);
        if (!g) return 0;
        if (pinta && m_limite) {
            const bool borde = tsl::gfx::Renderer::s_textBorder;
            tsl::gfx::Renderer::s_textBorder = false;
            if (fino()) {
                if (const auto G = tsl::gfx::FontManager::getOrCreateGlyph(cp, false, tsl::gfx::Renderer::toPixels(px)))
                    r->renderGlyph(G.get(), fx(x), fy(base), tsl::Color(c.r, c.g, c.b, m_limite));
            } else r->renderGlyph(g.get(), x, base, tsl::Color(c.r, c.g, c.b, m_limite));
            tsl::gfx::Renderer::s_textBorder = borde;
        }
        return int(g->xAdvance * g->currFontSize);
    }
    void recorta(int y0, int y1, int x0 = 0, int x1 = kAncho) {
        if (m_n) {
            const auto& z = m_z[m_n - 1];
            y0 = std::max(y0, z[0]); y1 = std::min(y1, z[1]); x0 = std::max(x0, z[2]); x1 = std::min(x1, z[3]);
        }
        y0 = std::clamp(y0, 0, kAlto);  y1 = std::clamp(y1, y0, kAlto);
        x0 = std::clamp(x0, 0, kAncho); x1 = std::clamp(x1, x0, kAncho);
        m_z[m_n] = { y0, y1, x0, x1 };
        ++m_n;
        r->enableScissoring(x0, y0, x1 - x0, y1 - y0);
    }
    void suelta() { r->disableScissoring(); --m_n; }
private:
    tsl::gfx::Renderer* r;
    int m_limite = 15, m_n = 0;
    std::array<std::array<int, 4>, 6> m_z{};
};

inline Tono tono(const tsl::Color& c) { return { uint8_t(c.r), uint8_t(c.g), uint8_t(c.b) }; }

// ---- Texto suelto (tablas): misma letra en todas partes ----------------------------------
inline float anchoTexto(const std::string& s, int px) {
    struct Nada {
        void rect(int, int, int, int, Tono) {}
        void pixel(int, int, Tono, int) {}
        void recorta(int, int, int, int) {}
        void suelta() {}
        static constexpr bool fino() { return false; }
        static constexpr int fx(int x) { return x; }
        static constexpr int fy(int y) { return y; }
        static constexpr int real() { return 0; }
        int otro(uint32_t cp, int px, int, int, Tono, bool) {
            const auto g = tsl::gfx::FontManager::getOrCreateGlyph(cp, false, px);
            return g ? int(g->xAdvance * g->currFontSize) : 0;
        }
    } l;
    return Dibujo(l, paleta()).mide(Letra::Media, px, s);
}
// y: línea base. Si se da otro color, es el de lo que va entre paréntesis
inline void escribe(tsl::gfx::Renderer* r, const std::string& s, int x, int y, int px, const tsl::Color& c, const tsl::Color* entre = nullptr) {
    if (s.empty()) return;
    Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
    Dibujo d(l, paleta());
    if (!entre) { d.textoBase(Letra::Media, px, x, y, s, tono(c)); return; }
    float p = x;
    for (size_t i = 0; i < s.size();) {
        const bool dentro = i && s[i - 1] == '(';
        size_t j = s.find(dentro ? ')' : '(', i);
        j = j == std::string::npos ? s.size() : dentro ? std::max(j, i + 1) : j + 1;
        const std::string trozo = s.substr(i, j - i);
        d.textoBase(Letra::Media, px, p, y, trozo, tono(dentro ? *entre : c));
        p += d.mide(Letra::Media, px, trozo);
        i = j;
    }
}

// ---- Las piezas de libtesla con el diseño OQB --------------------------------------------
// Solo cambia el dibujo y el tamaño: el toque, mantener A, los sonidos y las órdenes son los de
// la pieza original (B).
template <class B> class Vestida : public B {
public:
    using B::B;
    const char* explica = "";               // para qué sirve, debajo del nombre
    bool esAtajo = false;                   // su valor es un atajo de botones
    int  marca = -1;                        // redondel de elegir uno: 1 marcado, 0 vacío, -1 sin él
    void layout(u16, u16, u16, u16) override {
        const bool mini = this->m_listItemHeight < tsl::style::ListItemDefaultHeight;
        this->setBoundaries(kX0, this->getY(), kX1 - kX0, *explica ? kFila : mini ? kFilaMini : kFilaPagina);
    }
    void drawSeparators(tsl::gfx::Renderer*) override {}
    void drawClickFlash(tsl::gfx::Renderer*) override {}
    void drawFocusBackground(tsl::gfx::Renderer*) override {}
    void drawHighlight(tsl::gfx::Renderer*) override {
        this->updateShakeOffset(ult::nowNs());
        ult::onTrackBar.store(false, std::memory_order_release);
    }
    void draw(tsl::gfx::Renderer* r) override {
        const u64 ahora = ult::nowNs();
        const bool dedo = (this->m_touched && this->m_touchShown && ult::touchInBounds) ||
                          (B::s_tapItem == this && ahora - B::s_tapNs < B::kTapFlashNs);
        const bool sel = this->m_focused || dedo;
        if (!this->m_focused) this->x = this->y = 0;
        const int y = this->getY(), h = this->getHeight(), cy = y + h / 2;
        const Paleta& p = paleta();
        Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
        Dibujo d(l, p);
        if (sel) d.seleccion(y, h, this->x, this->y);
        // Mantener A y descargas: la fila se va llenando
        if (const float pct = ult::displayPercentage.load(std::memory_order_acquire); pct > 0 && (this->m_focused || this->m_flags.m_isTouchHolding))
            l.rect(kX0, y, int((kX1 - kX0) * std::min(pct, 100.f) / 100), h, tono(tsl::progressColor));

        const auto& f = this->m_flags;
        const bool apagada = this->isLocked;
        const Tono cn = f.m_hasCustomTextColor ? tono(this->m_customTextColor) : sel ? p.selTexto : apagada ? p.gris : p.texto;
        const float seg = this->m_focused ? (ahora - this->timeIn_ns) * 1e-9f : 0;
        const bool enCurso = this->m_value == ult::INPROGRESS_SYMBOL, fallo = this->m_value == ult::CROSSMARK_SYMBOL;

        if constexpr (std::is_base_of_v<tsl::elm::ToggleListItem, B>) {
            const bool bloqueado = apagada || this->m_lockedLook;
            const float v = this->m_switchInit ? this->currentSwitchP() : float(this->m_state);
            if (!this->m_switchInit) { this->m_switchInit = true; this->m_switchTargetP = this->m_switchAnimFromP = v; this->m_switchAnimStartNs = 0; }
            constexpr int fin = kDerecha0 - Dibujo<Lienzo>::kInterruptor - 14;
            if (*explica) d.filaExplicada(y, this->m_text_clean, cn, explica, "", {}, "", seg, fin);
            else d.filaPagina(y, h, this->m_text_clean, cn, "", {}, seg, fin);
            d.interruptor(kDerecha0 - Dibujo<Lienzo>::kInterruptor, cy, v, bloqueado);
        } else if (f.m_radioSelector) {
            bool elegida = enCurso || fallo || this->m_value == ult::CHECKMARK_SYMBOL;
            std::string rotulo;
            if (f.m_radioLabelSelector) {
                if (enCurso || fallo) rotulo = this->m_radioSelectorFooter;
                else rotulo = this->radioSelectorLabel(&elegida);
            }
            d.filaPagina(y, h, this->m_text_clean, cn, rotulo, sel ? p.selTexto : p.acento, seg, kDerecha0 - 34);
            d.redondel(kDerecha0 - 22, cy, elegida, enCurso ? tono(tsl::s2RadioInprogressColor) : fallo ? tono(tsl::invalidTextColor) : p.acento,
                       sel ? p.sel : p.fondo);
        } else {
            const auto tiene = [this](const std::string& s) { return this->m_value.find(s) != std::string::npos; };
            const bool trabaja = enCurso || (ult::runningInterpreter.load(std::memory_order_acquire) &&
                                             (tiene(ult::DOWNLOAD_SYMBOL) || tiene(ult::UNZIP_SYMBOL) || tiene(ult::COPY_SYMBOL)));
            const bool vacio = this->m_value == ult::OPTION_SYMBOL;
            const Tono cv = trabaja ? tono(tsl::inprogressTextColor) : fallo ? tono(tsl::invalidTextColor)
                          : f.m_hasCustomValueColor ? tono(this->m_customValueColor)
                          : this->m_value == ult::DROPDOWN_SYMBOL || (vacio && (!*explica || esAtajo)) || f.m_faint ? p.gris
                          : sel ? p.selTexto : p.acento;
            if (marca >= 0) {
                if (*explica) d.filaExplicada(y, this->m_text_clean, cn, explica, "", {}, "", seg, kDerecha0 - 34);
                else d.filaPagina(y, h, this->m_text_clean, cn, "", {}, seg, kDerecha0 - 34);
                d.redondel(kDerecha0 - 22, cy, marca || enCurso || fallo,
                           enCurso ? tono(tsl::s2RadioInprogressColor) : fallo ? tono(tsl::invalidTextColor) : p.acento, sel ? p.sel : p.fondo);
                return;
            }
            const std::string& valor = enCurso ? ult::THROBBER_SYMBOLS[(ahora / 166'000'000ULL) % ult::THROBBER_SYMBOLS.size()] : this->m_value;
            if (!*explica) d.filaPagina(y, h, this->m_text_clean, cn, valor, cv, seg);
            else {
                const bool conAtajo = esAtajo && !vacio && !valor.empty();
                d.filaExplicada(y, this->m_text_clean, cn, explica,
                                valor == ult::DROPDOWN_SYMBOL ? "" : vacio ? tx().ninguno : valor == ult::HOLD_A_SYMBOL ? tx().mantenA : valor,
                                cv, conAtajo ? atajoDeIconos(valor) : "", seg);
            }
        }
    }
};
using ListItem       = Vestida<tsl::elm::ListItem>;
using SilentListItem = Vestida<tsl::elm::SilentListItem>;
using ToggleListItem = Vestida<tsl::elm::ToggleListItem>;

// Fila de un paquete con ;linea= (para qué sirve) o ;marcado= (redondel de elegir uno)
class FilaPaquete : public Vestida<tsl::elm::ListItem> {
public:
    FilaPaquete(const std::string& texto, const std::string& valor, bool mini, const std::string& linea, int marcada)
        : Vestida(texto, valor, mini), m_linea(traduce(linea)) { explica = m_linea.c_str(); marca = marcada; }
private:
    std::string m_linea;
};
using DummyListItem  = tsl::elm::DummyListItem;                 // no se ve

template <class B> class Deslizador : public B {
public:
    using B::B;
    const char* explica = "";               // para qué sirve, entre el nombre y la barra
    // Los límites están puestos para que la barra (que la pieza original calcula desde ellos
    // para el toque) quede de x = 31 a x = 417, o desde 68 si lleva un icono delante.
    void layout(u16, u16, u16, u16) override { this->setBoundaries(-28, this->getY(), 481, !this->m_showLabel ? 84 : *explica ? kDeslizadorLinea : kDeslizador); }
    // La pieza original busca la barra a 53 px del borde; con la explicación está más abajo
    bool onTouch(tsl::elm::TouchEvent e, s32 cx, s32 cy, s32 px, s32 py, s32 ix, s32 iy) override {
        const s32 b = baja();
        return B::onTouch(e, cx, cy - b, px, py - b, ix, iy - b);
    }
    void drawSeparators(tsl::gfx::Renderer*) override {}
    void drawClickFlash(tsl::gfx::Renderer*) override {}
    void drawHighlight(tsl::gfx::Renderer*) override {
        this->triggerClick = this->m_clickActive = false;
        this->updateShakeOffset(ult::nowNs());
        ult::onTrackBar.store(true, std::memory_order_release);
    }
    void draw(tsl::gfx::Renderer* r) override {
        const bool dedo = this->touchInSliderBounds, fijo = this->m_unlockedTrackbar;
        this->m_drawFrameless = false;
        if (this->m_focused) {
            this->touchInSliderBounds = false;
            if (fijo != ult::unlockedSlide.load(std::memory_order_acquire)) ult::unlockedSlide.store(fijo, std::memory_order_release);
        } else this->tsl::elm::Element::x = this->tsl::elm::Element::y = 0;
        if constexpr (std::is_base_of_v<tsl::elm::NamedStepTrackBarV2, B>)
            if (this->currentDescIndex != this->m_index && size_t(this->m_index) < this->m_stepDescriptions.size()) {
                this->currentDescIndex = this->m_index;
                this->m_selection = this->m_stepDescriptions[this->m_index];
            }
        if (this->m_usingNamedStepTrackbar)
            this->m_valuePart = size_t(this->m_index) < this->m_selectionShown.size() ? this->m_selectionShown[this->m_index] : this->m_selection;
        else
            this->m_valuePart = ult::to_string(this->m_value) + (this->m_units.empty() || this->m_units == "°C" || this->m_units == "°F" ? "" : " ") + this->m_units;

        const bool sel = this->m_focused || dedo;
        const bool abierta = dedo || (this->m_focused && (fijo || ult::allowSlide.load(std::memory_order_acquire)) && !(fijo && this->m_keyRHeld));
        const int y = this->getY();
        const Paleta& p = paleta();
        Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
        Dibujo d(l, p);
        if (sel) d.seleccion(y, this->getHeight(), this->tsl::elm::Element::x, this->tsl::elm::Element::y);
        if (!this->m_icon.empty())
            d.texto(Letra::Media, 26, 31, this->barCenterY(), this->m_icon, this->m_value > this->m_minValue ? (sel ? p.selTexto : p.texto) : p.gris);
        const float v = this->m_maxValue > this->m_minValue ? float(this->m_value - this->m_minValue) / (this->m_maxValue - this->m_minValue) : 0;
        const bool pasos = this->m_usingNamedStepTrackbar || this->m_usingStepTrackbar;
        d.deslizador(y, this->m_showLabel ? this->m_labelShown : "", this->m_valuePart,
                     { this->barX(), this->barWidth(), this->barCenterY() + baja(), v, pasos ? this->m_numSteps : 0, abierta }, sel, explica);
    }
private:
    int baja() const { return *explica ? kDeslizadorLinea - kDeslizador : 0; }
};
using TrackBarV2          = Deslizador<tsl::elm::TrackBarV2>;
using StepTrackBarV2      = Deslizador<tsl::elm::StepTrackBarV2>;
using NamedStepTrackBarV2 = Deslizador<tsl::elm::NamedStepTrackBarV2>;

// Título de una parte de la lista, con un dato a la derecha si se le da
class CategoryHeader : public tsl::elm::CategoryHeader {
public:
    using tsl::elm::CategoryHeader::CategoryHeader;
    void setValue(const std::string& v, const tsl::Color& c = tsl::headerTextColor) { m_dato = v; m_color = tono(c); }
    void clearValue() { m_dato.clear(); }
    void layout(u16, u16, u16, u16) override { setBoundaries(getX(), getY(), getWidth(), kSeccion); }
    void draw(tsl::gfx::Renderer* r) override {
        Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
        Dibujo(l, paleta()).seccion(getY(), getText(), m_dato, m_color);
    }
private:
    std::string m_dato;
    Tono m_color;
};

// Tarjeta de una tabla: la original, con el fondo alineado con los títulos
class TableDrawer : public tsl::elm::TableDrawer {
public:
    TableDrawer(std::function<void(tsl::gfx::Renderer*, s32, s32, s32, s32)> f, bool sinFondo, size_t hueco, bool seDesplaza = false,
                bool = true, bool colorPropio = false, tsl::Color color = tsl::Color(0, 0, 0, 0))
        : tsl::elm::TableDrawer(std::move(f), true, hueco, seDesplaza), m_sinFondo(sinFondo), m_colorPropio(colorPropio), m_hueco(int(hueco)), m_color(tono(color)) {}
    void layout(u16, u16, u16, u16) override { setBoundaries(35, getY(), 363, getHeight()); }
    void draw(tsl::gfx::Renderer* r) override {
        if (!m_sinFondo) {
            Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
            Dibujo(l, paleta()).redondo(24, getY() - 4, 400, getHeight() + 20 - m_hueco, 14, m_colorPropio ? m_color : paleta().panel);
        }
        tsl::elm::TableDrawer::draw(r);
    }
private:
    bool m_sinFondo, m_colorPropio;
    int m_hueco;
    Tono m_color;
};

// Tarjeta de datos de la consola: nombre y valor (el que no cabe, se desliza)
class Tabla : public tsl::elm::Element {
public:
    Tabla(std::vector<Dato> f) : m_filas(std::move(f)), m_desde(ult::nowNs()) { m_isItem = false; m_isTable = true; }
    int alto() const { return Dibujo<Lienzo>::altoTabla(int(m_filas.size())); }
    void layout(u16, u16, u16, u16) override {}
    void draw(tsl::gfx::Renderer* r) override {
        Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
        Dibujo(l, paleta()).tabla(getY(), m_filas, (ult::nowNs() - m_desde) * 1e-9f);
    }
private:
    std::vector<Dato> m_filas;
    u64 m_desde;
};
inline void addTabla(tsl::elm::List* list, std::vector<Dato> filas) {
    auto* t = new Tabla(std::move(filas));
    list->addItem(t, u16(t->alto()));
}

// La tabla de datos de un overlay o paquete (tsl::elm::addInfoTable), con nuestra letra
inline void addInfoTable(tsl::elm::List* list, std::initializer_list<tsl::elm::InfoField> campos) {
    constexpr int columna = 120, px = 16, arriba = 20, abajo = 11, entre = 5;
    std::vector<std::pair<std::string, std::string>> filas;
    for (const auto& c : campos) {
        if (c.text.empty()) continue;
        const auto partes = tsl::wrapText(c.text, float(tsl::cfg::FramebufferWidth - 95 - columna), c.wrapMode, false, "", 0, px);
        for (size_t i = 0; i < partes.size(); ++i) filas.emplace_back(i ? std::string() : c.header, partes[i]);
    }
    if (filas.empty()) return;
    const u16 alto = u16(px * filas.size() + entre * (filas.size() - 1) + abajo);
    list->addItem(new TableDrawer([filas = std::move(filas), ct = tsl::sectionTextColor, cd = tsl::infoTextColor](tsl::gfx::Renderer* r, s32 x, s32 y, s32, s32) {
        for (size_t i = 0; i < filas.size(); ++i) {
            const int base = y + arriba + int(i) * (px + entre);
            escribe(r, filas[i].first, x + 13, base, px, ct);
            escribe(r, filas[i].second, x + columna, base, px, cd);
        }
    }, false, abajo, true), alto);
}

}   // namespace oqb
