# Entorno para compilar Ultrahand: devkitPro + la libnx en desarrollo que necesita la 2.6.5
# (la 4.12.0 publicada aún no trae omm.h ni NacpStruct::lang_data; desde el 28-09-2026 cambian
# los nombres de btm que usa el código, así que se fija el commit anterior).
FROM devkitpro/devkita64:20260219
RUN git clone -q https://github.com/switchbrew/libnx /opt/libnx-src \
 && cd /opt/libnx-src && git checkout -q cd824f90 \
 && . /etc/profile.d/devkit-env.sh \
 && make -C nx -j"$(nproc)" && make -C nx install \
 && rm -rf /opt/libnx-src
