/********************************************************************************
 * oqb_menu.hpp - Las páginas con diseño OQB
 *
 *   Marco  - Overlays y Paquetes: cabecera, pestañas, lista y pie (también con el dedo)
 *   Pagina - lo mismo para Ajustes, Opciones, Controles y los paquetes
 *   Fila   - un overlay o paquete
 *   Tarjeta - el juego abierto y la velocidad de la consola
 *   El dibujo está en oqb_dibujo.hpp. Los colores salen del tema activo.
 *
 *  Licensed under GPLv2
 *  Copyright (c) 2026 OH! QUÉ BACÁN
 *  Parte de una versión modificada de Ultrahand Overlay, de ppkantorski
 *  (https://github.com/ppkantorski/Ultrahand-Overlay)
 ********************************************************************************/
#pragma once
// Se incluye desde main.cpp, después de utils.hpp
#include <zlib.h>
#include "oqb_piezas.hpp"

namespace oqb {

inline const std::string ARCHIVO = "/config/ultrahand/descripciones.ini";

// ---- Lo que se lee de la consola, una vez por segundo ------------------------------------
struct Datos {
    std::string temp, bateria, hora;
    std::string juego;                      // nombre del juego abierto
    bool hayJuego = false;
    std::array<Dato, 3> datos;              // los de la tarjeta
    static Datos& get() { static Datos d; return d; }

    void lee(bool tarjeta) {
        const u64 ahora = ult::nowNs();
        if (m_leido && ahora - m_leido < 1'000'000'000ULL) return;
        m_leido = ahora;
        // Ajustes > Widget: temperatura del procesador y de la placa, batería y hora
        const auto grados = [](Result (*lee)(float*)) {
            float t = 0;
            return R_SUCCEEDED(lee(&t)) && t > 0 ? std::to_string(int(std::lround(t))) : std::string();
        };
        temp = ult::hideSOCTemp ? "" : grados([](float* t) -> Result { return ult::ReadSocTemperature(t); });
        if (!ult::hidePCBTemp)
            if (const std::string placa = grados([](float* t) -> Result { return ult::ReadPcbTemperature(t); }); !placa.empty())
                temp += (temp.empty() ? "" : "/") + placa;
        if (!temp.empty()) temp += "°C";
        uint32_t b = 0;
        bool carga = false;
        if (!ult::hideBattery) ult::powerGetDetails(&b, &carga);
        bateria = b ? std::to_string(std::min(b, 100u)) + " %" : "";
        hora.clear();
        if (!ult::hideClock) {
            const time_t s = time(nullptr);
            struct tm h;
            char f[16];
            const bool doce = ult::datetimeFormat.find("%I") != std::string::npos || ult::datetimeFormat.find("%r") != std::string::npos ||
                              ult::datetimeFormat.find("%l") != std::string::npos;
            ult::formatTime(f, sizeof(f), doce ? "%I:%M" : "%H:%M", ult::localTime(s, &h));
            hora = f;
        }
        if (tarjeta) leeTarjeta();
    }
    void olvida() { m_leido = 0; }

    // El juego abierto (0, ninguno); con miraJuego, también su nombre, en «juego»
    static u64 idJuego() {
        u64 pid = 0, id = 0;
        return R_SUCCEEDED(pmdmntGetApplicationProcessId(&pid)) && R_SUCCEEDED(pmdmntGetProgramId(&id, pid)) ? id : 0;
    }
    u64 miraJuego() {
        const u64 id = idJuego();
        hayJuego = id != 0;
        if (hayJuego) {
            if (id != m_titulo) { m_titulo = id; juego = nombreDe(id); }
            if (juego.empty()) juego = tx().juegoAbierto;
        }
        return id;
    }
private:
    u64 m_leido = 0, m_titulo = 0;
    std::string m_sd;                       // una vez por apertura: en tarjetas grandes puede tardar

    void leeTarjeta() {
        const auto& t = tx();
        if (miraJuego()) {
            bool alguna = false;
            datos = { Dato{ "CPU", "-" }, Dato{ "GPU", "-" }, Dato{ "RAM", "-" } };
            if (R_SUCCEEDED(clkrstInitialize())) {
                static constexpr PcvModuleId M[] = { PcvModuleId_CpuBus, PcvModuleId_GPU, PcvModuleId_EMC };
                for (int i = 0; i < 3; ++i) {
                    ClkrstSession s;
                    if (R_FAILED(clkrstOpenSession(&s, M[i], 3))) continue;
                    u32 hz = 0;
                    if (R_SUCCEEDED(clkrstGetClockRate(&s, &hz)) && hz) { datos[i].valor = std::to_string((hz + 500'000) / 1'000'000) + " MHz"; alguna = true; }
                    clkrstCloseSession(&s);
                }
                clkrstExit();
            }
            if (alguna) return;                 // si la consola no da ninguna, lo de cuando no hay juego
        } else {
            juego = t.sinJuego;
            m_titulo = 0;
        }
        if (m_sd.empty()) {
            s64 libre = 0;
            FsFileSystem* sd = fsdevGetDeviceFileSystem("sdmc");
            m_sd = sd && R_SUCCEEDED(fsFsGetFreeSpace(sd, "/", &libre)) ? conDecimal(libre / 1073741824.0, " GB") : "-";
        }
        // La memoria del sistema, de la que salen los overlays (la misma cifra que da Ajustes)
        u64 usada = 0, total = 0;
        const bool ok = R_SUCCEEDED(svcGetSystemInfo(&usada, 1, INVALID_HANDLE, 2)) && R_SUCCEEDED(svcGetSystemInfo(&total, 0, INVALID_HANDLE, 2)) && total >= usada;
        NifmInternetConnectionType tipo = NifmInternetConnectionType_WiFi;
        NifmInternetConnectionStatus estado{};
        u32 senal = 0;
        bool red = false;
        if (R_SUCCEEDED(nifmInitialize(NifmServiceType_User))) {
            red = R_SUCCEEDED(nifmGetInternetConnectionStatus(&tipo, &senal, &estado)) && estado == NifmInternetConnectionStatus_Connected;
            nifmExit();
        }
        datos = { Dato{ t.sdLibre, m_sd }, Dato{ t.memoriaLibre, ok ? conDecimal((total - usada) / 1048576.0, " MB") : "-" },
                  Dato{ red && tipo == NifmInternetConnectionType_Ethernet ? "LAN" : "Wi-Fi", red ? t.conectado : t.sinRed } };
    }
    static std::string conDecimal(double v, const char* unidad) {
        char f[24];
        snprintf(f, sizeof(f), "%.1f%s", v, unidad);
        return f;
    }
    // El nombre del juego en el idioma de la consola; vacío si no se puede leer
    static std::string nombreDe(u64 id) {
        std::unique_ptr<NsApplicationControlData> d(new (std::nothrow) NsApplicationControlData);
        if (!d || R_FAILED(nsInitialize())) return "";
        u64 n = 0;
        const Result rc = nsGetApplicationControlData(NsApplicationControlSource_Storage, id, d.get(), sizeof(*d), &n);
        nsExit();
        if (R_FAILED(rc) || n < sizeof(NacpStruct)) return "";
        auto& titulos = d->nacp.lang_data;
        if (d->nacp.titles_data_format == 1) {       // juegos recientes: los nombres van comprimidos
            constexpr size_t kTodos = sizeof(NacpLanguageEntry) * 32;
            std::unique_ptr<u8[]> fuera(new (std::nothrow) u8[kTodos]());
            const u32 largo = titulos.compressed_data.buffer_size;
            z_stream z{};
            if (!fuera || largo > sizeof(titulos.compressed_data.buffer) || inflateInit2(&z, -15) != Z_OK) return "";
            z.next_in = titulos.compressed_data.buffer;
            z.avail_in = largo;
            z.next_out = fuera.get();
            z.avail_out = kTodos;
            const int fin = inflate(&z, Z_FINISH);
            inflateEnd(&z);
            if (fin != Z_STREAM_END) return "";
            std::memcpy(titulos.lang, fuera.get(), sizeof(titulos.lang));
            d->nacp.titles_data_format = 0;
        }
        const auto texto = [](const NacpLanguageEntry& e) { return std::string(e.name, std::find(e.name, std::end(e.name), '\0')); };
        NacpLanguageEntry* e = nullptr;
        std::string s;
        if (R_SUCCEEDED(nacpGetLanguageEntry(&d->nacp, &e)) && e) s = texto(*e);
        for (size_t i = 0; s.empty() && i < std::size(titulos.lang); ++i) s = texto(titulos.lang[i]);
        for (char& c : s) if (c == '\n' || c == '\r') c = ' ';
        return s;
    }
};

// ---- Overlays fijados en un juego ----------------------------------------------------------
// En overlays.ini, en la sección de cada overlay, una clave por juego: "oqb_juego_<id>=true".
// Así se van con el overlay si se elimina, y el Ultrahand original las ignora.
inline const std::string FIJADO = "oqb_juego_";
inline std::string claveJuego(u64 id) {
    char f[17];
    snprintf(f, sizeof(f), "%016llX", static_cast<unsigned long long>(id));
    return FIJADO + f;
}
// La lista se arma antes de que se abra el menú, quizá con otro juego: al mostrarse se revisa
inline bool recienAbierto = false;

// ---- Elementos de la lista ---------------------------------------------------------------
class Hueco : public tsl::elm::Element {
public:
    Hueco() { m_isItem = false; }
    void draw(tsl::gfx::Renderer*) override {}
    void layout(u16, u16, u16, u16) override {}
};

class Seccion : public tsl::elm::Element {
public:
    Seccion(std::string t) : m_t(std::move(t)) { m_isItem = false; }
    void draw(tsl::gfx::Renderer* r) override { Lienzo l(r, kListaY, kPieY); Dibujo(l, paleta()).seccion(getY(), m_t); }
    void layout(u16, u16, u16, u16) override {}
private:
    std::string m_t;
};

class Aviso : public tsl::elm::Element {
public:
    Aviso(const char* t, const char* a, const char* b) : m_t(t), m_a(a), m_b(b) { m_isItem = false; }
    void draw(tsl::gfx::Renderer* r) override { Lienzo l(r, int(ult::activeHeaderHeight), kPieY); Dibujo(l, paleta()).aviso(getY(), m_t, m_a, m_b); }
    void layout(u16, u16, u16, u16) override {}
private:
    std::string m_t, m_a, m_b;
};

// Hereda de ListItem para conservar el toque, la pulsación larga y la vuelta al mismo sitio.
class Fila : public tsl::elm::ListItem {
public:
    bool muda = false;                      // sin sonido al pulsar A
    bool esOverlay = false, favorita = false, fijada = false;
    size_t indice = 0;                      // su puesto en la página
    std::string clave, nombre, desc, combo;

    Fila(const std::string& texto, const std::string& visible) : ListItem(texto), clave(texto), nombre(visible) { disableClickAnimation(); }

    void layout(u16, u16, u16, u16) override {}
    void drawSeparators(tsl::gfx::Renderer*) override {}
    void drawFocusBackground(tsl::gfx::Renderer*) override {}
    void drawClickFlash(tsl::gfx::Renderer*) override {}
    void drawHighlight(tsl::gfx::Renderer*) override {
        updateShakeOffset(ult::nowNs());
        ult::onTrackBar.store(false, std::memory_order_release);
    }
    void draw(tsl::gfx::Renderer* r) override {
        const bool dedo = m_touched && m_touchShown && ult::touchInBounds;
        const bool sel = m_focused || dedo;
        if (!m_focused) x = y = 0;
        Lienzo l(r, kListaY, kPieY);
        Dibujo d(l, paleta());
        // El valor es la versión; en la fila de Ocultos es un símbolo, que no se muestra
        d.fila(getY(), nombre, desc, m_value == ult::DROPDOWN_SYMBOL ? "" : m_value, combo, favorita, sel, isLocked,
               m_focused ? (ult::nowNs() - timeIn_ns) * 1e-9f : 0, x, y, fijada);
    }
    bool onClick(u64 keys) override {
        if (muda && !isLocked) return Element::onClick(keys);
        return ListItem::onClick(keys);
    }
};

// El juego abierto y la velocidad de la consola; sin juego, SD, memoria y red. No se elige.
class Tarjeta : public tsl::elm::Element {
public:
    static constexpr int kAlto = 13 + kTarjeta;
    Tarjeta() { m_isItem = false; }
    void layout(u16, u16, u16, u16) override {}
    void draw(tsl::gfx::Renderer* r) override {
        const auto& d = Datos::get();
        Lienzo l(r, int(ult::activeHeaderHeight), kPieY);
        Dibujo(l, paleta()).tarjeta(getY() + 13, d.juego, d.hayJuego, d.datos);
    }
};

// La lista, que además sabe si queda algo por debajo del pie
class Lista : public tsl::elm::List {
public:
    bool conTarjeta = false;                // lleva la del juego abierto: hay que leer sus datos
    bool sigue() { return !m_items.empty() && m_items.back()->getBottomBound() > kPieY; }
};

// ---- Piezas para paquetes ------------------------------------------------------------------
// Una sección con ";mode=table" y ";oqb=<pieza>" se dibuja con nuestro diseño. El Ultrahand
// original no conoce ";oqb=" y muestra la tabla:
//   tarjeta       el juego abierto y la velocidad de la consola
//   seccion       título de una parte, con un dato a la derecha:  'Título' 'dato'
//   aviso         un título y dos líneas, una por renglón
//   datos         nombre y valor en cada renglón
//   nota          tarjeta con una línea por renglón; nota_consola empieza por el modelo
class Nota : public tsl::elm::Element {
public:
    Nota(std::vector<std::string> l) : m_lineas(std::move(l)) { m_isItem = false; m_isTable = true; }
    int alto() const { return Dibujo<Lienzo>::altoNota(int(m_lineas.size())); }
    void layout(u16, u16, u16, u16) override {}
    void draw(tsl::gfx::Renderer* r) override { Lienzo l(r, int(ult::activeHeaderHeight), kPieY); Dibujo(l, paleta()).nota(getY(), m_lineas); }
private:
    std::vector<std::string> m_lineas;
};

inline bool tarjetaPuesta = false;          // la página que se está armando lleva la tarjeta del juego
inline void ponPieza(tsl::elm::List* list, const std::string& pieza, const std::vector<std::vector<std::string>>& renglones) {
    const auto celda = [&](size_t i, size_t j) { return i < renglones.size() && j < renglones[i].size() ? traduce(renglones[i][j]) : std::string(); };
    if (pieza == "tarjeta") {
        list->addItem(new Hueco(), 1);
        list->addItem(new Tarjeta(), Tarjeta::kAlto);
        list->addItem(new Hueco(), 12);
        tarjetaPuesta = true;
    } else if (pieza == "seccion") {
        auto* t = new CategoryHeader(celda(0, 0));
        t->setValue(celda(0, 1), tsl::bannerVersionTextColor);
        list->addItem(t);
    } else if (pieza == "aviso") {
        list->addItem(new Aviso(celda(0, 0).c_str(), celda(1, 0).c_str(), celda(2, 0).c_str()), 104);
    } else if (pieza == "datos") {
        std::vector<Dato> filas;
        for (size_t i = 0; i < renglones.size(); ++i) filas.push_back({ celda(i, 0), celda(i, 1) });
        addTabla(list, std::move(filas));
    } else if (pieza == "nota" || pieza == "nota_consola") {
        std::vector<std::string> lineas;
        if (pieza == "nota_consola") lineas.push_back(std::string(tx().sonPara) + modelo());
        for (size_t i = 0; i < renglones.size(); ++i) lineas.push_back(celda(i, 0));
        auto* n = new Nota(std::move(lineas));
        list->addItem(n, u16(n->alto()));
    }
}

// ---- Marcos ------------------------------------------------------------------------------
// Lo común: fondo, pestañas y pie, que atienden el dedo aquí (las zonas del pie original se apagan)
class Cuadro : public tsl::elm::OverlayFrame {
public:
    using OverlayFrame::OverlayFrame;
    void layout(u16 px, u16 py, u16 pw, u16 ph) override {
        setBoundaries(px, py, pw, ph);
        if (m_contentElement) {
            m_contentElement->setBoundaries(0, m_arriba, m_anchoLista, kPieY - m_arriba);
            m_contentElement->invalidate();
        }
    }
    bool onTouch(tsl::elm::TouchEvent e, s32 cx, s32 cy, s32 px, s32 py, s32 ix, s32 iy) override {
        const s32 borde = s32(ult::layerEdge);
        const char ini = boton(ix - borde, iy), act = boton(cx - borde, cy);
        const int pi = pestana(ix - borde, iy), pa = pestana(cx - borde, cy);
        if (e == tsl::elm::TouchEvent::Release) {
            m_tocado = 0;
            if (ini) { if (ini == act) pulsa(ini); return true; }
            if (pi >= 0) { if (pi == pa) pestanaPedida = pi; return true; }
        } else {
            if (e == tsl::elm::TouchEvent::Touch && (ini || pi >= 0)) triggerNavigationFeedback();
            m_tocado = ini && ini == act ? ini : 0;
            if (ini || pi >= 0) return true;
        }
        return OverlayFrame::onTouch(e, cx, cy, px, py, ix, iy);
    }
protected:
    int m_arriba = kListaY, m_anchoLista = kAncho, m_zonas[3][2] = {};
    char m_tocado = 0;
    Lista* m_lista = nullptr;
    std::vector<Boton> m_pie;

    void empieza() {
        ult::activeHeaderHeight = m_arriba;
        pestanaPedida = -1;
        opcionesPedidas = false;
        Datos::get().olvida();
    }
    // Devuelve si el fondo es liso (sin imagen ni cristal)
    bool fondo(tsl::gfx::Renderer* r) {
        ult::activeHeaderHeight = m_arriba;      // al volver a esta página, la de encima pudo cambiarlo
        ult::noClickableItems.store(m_noClickableItems, std::memory_order_release);
        ult::backWidth.store(0, std::memory_order_release);
        ult::selectWidth.store(0, std::memory_order_release);
        ult::nextPageWidth.store(0, std::memory_order_release);
        ult::hasNextPageButton.store(false, std::memory_order_release);
        if (r->drawGlassBackdrop()) return false;
        if (!ult::limitedMemory && !ult::refreshWallpaper.load(std::memory_order_acquire) && !ult::wallpaperData.empty() && ult::correctFrameSize) {
            r->drawWallpaper();
            return false;
        }
        r->fillScreen(r->a(tsl::defaultBackgroundColor));
        return true;
    }
    static void pulsa(char b) {
        if (b == 'A') ult::simulatedSelect.store(true, std::memory_order_release);
        else if (b == 'B') ult::simulatedBack.store(true, std::memory_order_release);
        else if (b == 'Y') opcionesPedidas = true;
        else if (b <= kDerecha) ult::simulatedNextPage.store(true, std::memory_order_release);
    }
    char boton(s32 x, s32 y) const {
        if (y >= kPieY) for (const auto& b : m_pie) if (x >= b.x0 && x < b.x1) return b.tecla;
        return 0;
    }
    int pestana(s32 x, s32 y) const {
        if (y > 84 && y < kListaY) for (int i = 0; i < 3; ++i) if (x >= m_zonas[i][0] && x < m_zonas[i][1]) return i;
        return -1;
    }
};

class Marco : public Cuadro {
public:
    // pestana: 0 Overlays, 1 Paquetes. oculto: la lista de ocultos (B vuelve en vez de cerrar)
    Marco(const std::string& titulo, const std::string& version, bool nada, int pestana, bool oculto)
        : Cuadro(titulo, version, nada, ""), m_pestana(pestana), m_oculto(oculto) { empieza(); }
    void pon(Lista* l) { m_lista = l; setContent(l); }

    void draw(tsl::gfx::Renderer* r) override {
        Datos& dt = Datos::get();
        dt.lee(m_pestana == 0 && !m_oculto);
        const bool liso = fondo(r);
        if (m_contentElement) m_contentElement->frame(r);
        {
            Lienzo l(r);
            Dibujo d(l, paleta());
            const auto& t = tx();
            if (liso && m_lista && m_lista->sigue()) d.difumina();
            d.cabecera(dt.temp, dt.bateria, dt.hora, ult::touchingMenu.load(std::memory_order_acquire));
            d.pestanas({ t.overlays, sinPaquetes ? t.controles : t.paquetes, t.ajustes }, m_pestana, m_zonas);
            m_pie.clear();
            if (!m_noClickableItems) m_pie.push_back({ 'A', t.abrir });
            m_pie.push_back({ 'B', m_oculto ? t.volver : t.cerrar });
            if (!m_noClickableItems) m_pie.push_back({ 'Y', t.opciones });
            d.pie(m_pie, m_tocado);
        }
        tsl::drawEdgeSeparator(r);
    }
private:
    int m_pestana;
    bool m_oculto;
};

// Ajustes, Opciones, Controles y paquetes. Se crea igual que tsl::elm::OverlayFrame.
class Pagina : public Cuadro {
public:
    Pagina(const std::string& titulo, const std::string& sub, bool nada = false, const std::string& modo = {}, const std::string& color = {},
           const std::string& izquierda = {}, const std::string& derecha = {})
        : Cuadro(titulo, sub, nada, modo, color, izquierda, derecha), m_desde(ult::nowNs()) {
        m_anchoLista = 420;                       // deja sitio a la barra de desplazamiento
        m_arriba = kCabecera;
        empieza();
    }
    // Controles (1) y Ajustes (2) son pestañas; se llama antes de setContent
    void conPestanas(int activa) { m_pestana = activa; ult::activeHeaderHeight = m_arriba = kListaY; }
    void setContent(Lista* l) { m_lista = l; OverlayFrame::setContent(l); }

    void draw(tsl::gfx::Renderer* r) override {
        Datos& dt = Datos::get();
        dt.lee(m_lista && m_lista->conTarjeta);
        const bool liso = fondo(r);
        if (m_contentElement) m_contentElement->frame(r);
        {
            Lienzo l(r);
            Dibujo d(l, paleta());
            const auto& t = tx();
            if (liso && m_lista && m_lista->sigue()) d.difumina();
            const bool deUltrahand = m_title == ult::CAPITAL_ULTRAHAND_PROJECT_NAME && m_subtitle.find("Ultrahand Package") == std::string::npos &&
                                     m_subtitle.find("Ultrahand Script") == std::string::npos;
            if (deUltrahand) d.cabecera(dt.temp, dt.bateria, dt.hora, ult::touchingMenu.load(std::memory_order_acquire) && tsl::logoIsTouchable());
            else {
                std::string sub = m_subtitle;
                if (const size_t i = sub.find("?Ultrahand Script"); i != std::string::npos) sub.erase(i);
                const int fin = m_showWidget ? d.estado(dt.temp, dt.bateria, dt.hora) : kAncho - 24;
                d.titulo(m_title, sub, (ult::nowNs() - m_desde) * 1e-9f, fin);
            }
            if (m_pestana >= 0) d.pestanas({ t.overlays, sinPaquetes ? t.controles : t.paquetes, t.ajustes }, m_pestana, m_zonas);
            else l.rect(0, kCabecera - 1, kAncho, 1, paleta().linea);

            m_pie.clear();
            // Con una orden en marcha libtesla no reparte el dedo: atiende ella dos zonas del pie
            const bool trabajando = ult::runningInterpreter.load(std::memory_order_acquire) &&
                (ult::downloadPercentage.load(std::memory_order_acquire) != -1 || ult::unzipPercentage.load(std::memory_order_acquire) != -1 ||
                 ult::copyPercentage.load(std::memory_order_acquire) != -1);
            if (trabajando) {
                m_pie.push_back({ 'X', t.ocultar });
                m_pie.push_back({ 'R', t.cancelar });
                d.pie(m_pie, ult::touchingBack.load(std::memory_order_acquire) ? 'X' : ult::touchingSelect.load(std::memory_order_acquire) ? 'R' : 0);
                ult::halfGap.store(float(m_pie[0].x0 + 5), std::memory_order_release);
                ult::backWidth.store(float(m_pie[0].x1 - m_pie[0].x0), std::memory_order_release);
                ult::selectWidth.store(float(m_pie[1].x1 - m_pie[0].x1), std::memory_order_release);
            } else {
                const bool enBarra = ult::onTrackBar.load(std::memory_order_acquire);
                if (!m_noClickableItems)
                    m_pie.push_back({ 'A', !enBarra ? t.elegir : ult::unlockedSlide.load(std::memory_order_acquire) ? t.usar : ult::allowSlide.load(std::memory_order_acquire) ? t.listo : t.ajustar });
                m_pie.push_back({ 'B', m_pestana == 1 ? t.cerrar : t.volver });
                if (!m_pageLeftName.empty())       m_pie.push_back({ kIzquierda, traduce(m_pageLeftName) });
                else if (!m_pageRightName.empty()) m_pie.push_back({ kDerecha, traduce(m_pageRightName) });
                d.pie(m_pie, m_tocado);
            }
        }
        tsl::drawEdgeSeparator(r);
    }
private:
    int m_pestana = -1;
    u64 m_desde;
};

}   // namespace oqb
