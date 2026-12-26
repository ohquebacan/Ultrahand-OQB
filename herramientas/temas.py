#!/usr/bin/env python3
"""Genera los 10 temas OQB en themes/ a partir de cinco colores por tema."""
import pathlib, re
RAIZ = pathlib.Path(__file__).resolve().parent.parent
# (nombres sin tilde: la consola no lista los que la llevan)
#        nombre       fondo    panel    línea    acento   acento 2
TEMAS = [("Verde OQB","0B0F0A","121711","2A3327","9DEA9A","34D583"),
         ("Ambar",    "000000","1B170E","2A2416","FFD25A","FFD25A"),
         ("Bosque",   "0F1513","0B2A23","1F3A33","E7FE25","E7FE25"),
         ("Grafito",  "000000","18191C","25282D","A9B8C8","A9B8C8"),
         ("Amatista", "0F0D12","18151D","2A2531","C0A8EE","C0A8EE"),
         ("Rojo",     "0E0E0E","191919","262626","F0364C","E0213A"),
         ("Neon",     "08060B","15121A","26202E","D0FF00","D0FF00"),
         ("Lima",     "000000","141414","232323","CCFF00","CCFF00"),
         ("Oscuro",   "0E0E0F","19191B","26262A","F2F2F2","E4A14B"),
         ("Miami",    "0B0F2B","151A3D","272D5C","00F0FF","FF5CA8")]
TX, GR, NEGRO = "F1F4EE", "A0A0A0", "000000"
BIEN, AVISO, FALLA = "9DEA9A", "E6B95C", "F09595"
def mezcla(a, b, p):
    return "".join("%02X" % round(int(a[i:i+2],16)+(int(b[i:i+2],16)-int(a[i:i+2],16))*p) for i in (0,2,4))
def tema(n, f, p, l, a, b):
    sel = mezcla(p, b, .10)
    claro = b if n == "Miami" else mezcla(a, "FFFFFF", .35)
    t = dict(bg_color=f, bg_alpha=15, text_color=TX, logo_color_1=TX, logo_color_2=b if n == "Oscuro" else a,
      dynamic_logo_color_1=TX, dynamic_logo_color_2=a, header_text_color=a, header_separator_color=a,
      default_overlay_color=TX, default_package_color=TX, default_script_color=a, overlay_text_color=TX,
      ult_overlay_text_color=TX, package_text_color=TX, ult_package_text_color=TX,
      banner_version_text_color=GR, overlay_version_text_color=GR, ult_overlay_version_text_color=GR,
      package_version_text_color=GR, ult_package_version_text_color=GR, star_color=a, selection_star_color=a,
      selection_bg_color=sel, selection_bg_alpha=15, selection_text_color=a, selection_value_text_color=a,
      highlight_color_1=a, highlight_color_2=claro, highlight_color_3=TX, highlight_color_4=a,
      click_color=b, click_alpha=7, click_text_color=TX, invert_bg_click_color="false",
      progress_color=b, progress_alpha=7, bottom_button_color=TX, bottom_text_color=TX, unfocused_color="666666",
      bottom_separator_color=l, top_separator_color=l, separator_color=l, separator_alpha=15,
      text_separator_color=l, scrollbar_color=l, scrollbar_wall_color=a, trackbar_full_color=b, trackbar_empty_color="444444",
      trackbar_slider_color=TX, trackbar_slider_border_color=l, trackbar_slider_malleable_color=a,
      table_bg_color=p, table_bg_alpha=15, table_border_color=l, table_info_text_color=a, table_section_text_color=TX,
      on_text_color=a, off_text_color=GR, inprogress_text_color=AVISO, invalid_text_color=FALLA, warning_text_color=FALLA,
      healthy_ram_text_color=BIEN, neutral_ram_text_color=AVISO, bad_ram_text_color=FALLA,
      clock_color=TX, temperature_color=GR, battery_color=GR, battery_charging_color=BIEN, battery_low_color=FALLA,
      widget_backdrop_color=p, widget_backdrop_alpha=15, widget_border_color=l,
      notification_border_color=l, notification_text_color=TX, notification_title_color=a, notification_time_color=GR,
      s2_radio_inner_color=NEGRO, s2_radio_inprogress_color=AVISO, s2_radio_ring_color="666666", s2_radio_selected_color=b,
      s2_toggle_circle_color=TX, s2_toggle_locked_circle_color="707070", s2_toggle_off_color="444444", s2_toggle_on_color=b)
    for g, x, y in (("highlight", a, claro), ("alt_highlight", claro, TX), ("table_border", l, l), ("widget_border", l, l)):
        for k, c in zip(("1","2","3","3_deep","4","4_deep"), (x, y, x, x, y, y)): t[f"s2_{g}_color_{k}"] = c
    return t
fuente = (RAIZ/"lib/libultrahand/libtesla/source/tesla.cpp").read_text()
claves = set(re.findall(r'^\s+\{"(\w+)",\s+"[^"]*"\},?$', fuente, re.M))
for fila in TEMAS:
    t = tema(*fila)
    assert set(t) == claves, (claves-set(t), set(t)-claves)
    (RAIZ/"themes"/f"{fila[0]}.ini").write_text("[theme]\n"+"".join(f"{k}={t[k]}\n" for k in sorted(t)), encoding="utf-8")
print(len(TEMAS), "temas,", len(claves), "colores cada uno")
