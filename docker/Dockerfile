# Build environment for the STC15F2K60S2 firmware (SDCC, stcgal)
# and the PC emulator (gcc, SDL2).
FROM debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        sdcc sdcc-ucsim make python3 python3-venv python3-pil ca-certificates \
        gcc libc6-dev libsdl2-dev \
    && rm -rf /var/lib/apt/lists/*

# stcgal is not packaged in Debian; install a pinned release into a venv.
RUN python3 -m venv /opt/stcgal \
    && /opt/stcgal/bin/pip install --no-cache-dir stcgal==1.10 \
    && ln -s /opt/stcgal/bin/stcgal /usr/local/bin/stcgal

WORKDIR /work
