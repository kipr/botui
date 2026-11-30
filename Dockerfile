# Pinned so the toolchain doesn't change underneath the build. Debian 13 is what
# the Wayland Wombat builds on: botui needs its Qt 6.8 (6.5 or later, for
# QDomDocument::ParseResult), and its CMake 3.31 still accepts the
# cmake_minimum_required(VERSION 2.8.x) in libkar and pcompiler, which CMake 4
# rejects.
FROM debian:13 AS botui-base

ENV TZ=America/Chicago
RUN ln -snf /usr/share/zoneinfo/$TZ /etc/localtime && echo $TZ > /etc/timezone

RUN apt-get update && \
    apt-get install -y \
    build-essential \
    ca-certificates \
    cmake \
    git \
    imagemagick \
    libssl-dev \
    libx11-dev \
    qt6-base-dev \
    qt6-base-dev-tools \
    qt6-declarative-dev \
    xdotool \
    xvfb \
    zlib1g-dev && \
    apt-get clean && \
    rm -rf /var/lib/apt/lists/*

# The KIPR libraries botui links against. libkar and pcompiler are at the
# versions wombat-os ships; libwallaby is at a master commit, which has the
# Debian 13 port this branch targets and no longer has the Create API.
# libwallaby's camera module downloads and builds OpenCV and libav, so its
# layer takes a while the first time. Each ref sits above its own layer so
# changing one doesn't rebuild the others.
ARG LIBKAR_REF=v1.0.0
RUN git clone --depth 1 --branch $LIBKAR_REF https://github.com/kipr/libkar.git /tmp/libkar && \
    cmake -S /tmp/libkar -B /tmp/libkar/build && \
    cmake --build /tmp/libkar/build -j "$(nproc)" && \
    cmake --install /tmp/libkar/build && \
    rm -rf /tmp/libkar

ARG PCOMPILER_REF=v1.0.0
RUN git clone --depth 1 --branch $PCOMPILER_REF https://github.com/kipr/pcompiler.git /tmp/pcompiler && \
    cmake -S /tmp/pcompiler -B /tmp/pcompiler/build && \
    cmake --build /tmp/pcompiler/build -j "$(nproc)" && \
    cmake --install /tmp/pcompiler/build && \
    rm -rf /tmp/pcompiler

# libwallaby is pinned by commit, which git clone --branch can't take, so it's
# fetched into an empty repository instead.
# libwallaby's tests stay on: with_tests=OFF failed to configure at v1.2.1.
# Its bundled libav has x86 inline assembly that current binutils rejects, so
# libav is built without assembly; nothing here depends on its speed.
# libwallaby downloads zlib.net's current release, which changes with every
# zlib release and doesn't arrive as a tarball on GitHub's runners. This pins
# 1.3.1 from GitHub.
# package_debian is off because libwallaby now packages a .deb after every
# build, which this image doesn't use.
ARG LIBWALLABY_REF=f8cf8f0a8698ca83763052e04693519924c2d632
RUN git init -q /tmp/libwallaby && \
    git -C /tmp/libwallaby fetch -q --depth 1 https://github.com/kipr/libwallaby.git $LIBWALLABY_REF && \
    git -C /tmp/libwallaby checkout -q FETCH_HEAD && \
    sed -i 's/--disable-filters/--disable-filters --disable-asm/' \
        /tmp/libwallaby/module/camera/dependencies/libav/CMakeLists.txt && \
    grep -q -- --disable-asm /tmp/libwallaby/module/camera/dependencies/libav/CMakeLists.txt && \
    sed -i 's|URL https://www.zlib.net/current/zlib.tar.gz|URL https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz URL_HASH SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23|' \
        /tmp/libwallaby/module/camera/dependencies/zlib/CMakeLists.txt && \
    ! grep -q zlib.net /tmp/libwallaby/module/camera/dependencies/zlib/CMakeLists.txt && \
    cmake -S /tmp/libwallaby -B /tmp/libwallaby/build \
        -Dwith_python_binding=OFF \
        -Dwith_xml_binding=OFF \
        -Dwith_documentation=OFF \
        -Dpackage_debian=OFF && \
    cmake --build /tmp/libwallaby/build -j "$(nproc)" && \
    cmake --install /tmp/libwallaby/build && \
    ldconfig && \
    rm -rf /tmp/libwallaby

# Compose and the devcontainer run as uid/gid 1000, which Debian leaves
# unassigned. Without an account, that user has no home directory.
RUN groupadd --gid 1000 dev && \
    useradd --uid 1000 --gid 1000 --create-home --shell /bin/bash dev

# A stub of wombat-os's network mode file. MODE 2 (Wi-Fi off) stops botui
# from trying to start the access point, which it does when the file is
# missing. Writable by any user because the build runs as uid 1000 and Dev
# Containers can remap the dev account to the Linux host's uid/gid.
RUN mkdir -p /home/kipr/wombat-os/configFiles /home/kipr/Documents/KISS && \
    printf 'MODE 2\nEVENT_MODE false\n' > /home/kipr/wombat-os/configFiles/wifiConnectionMode.txt && \
    chmod -R a+rwX /home/kipr

WORKDIR /home/dev/botui

CMD ["bash", "build.sh"]

FROM botui-base AS devcontainer

RUN apt-get update \
    && apt-get install -y \
        curl \
        fd-find \
        file \
        fish \
        fzf \
        gdb \
        gnupg \
        ripgrep \
        wget \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

# Final stage is default, so compose-based build is unaffected
FROM botui-base AS botui
