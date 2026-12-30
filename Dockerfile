# syntax=docker/dockerfile:1

FROM debian:bookworm-slim AS builder

RUN apt-get -o Acquire::Retries=5 update && apt-get -o Acquire::Retries=5 install -y --no-install-recommends \
    gcc \
    make \
    libc6-dev \
    libsdl2-dev \
    libsdl2-image-dev \
    libsdl2-ttf-dev \
    libsdl2-mixer-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

COPY Makefile ./
COPY include/ ./include/
COPY src/ ./src/

RUN make build

FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libsdl2-2.0-0 \
    libsdl2-image-2.0-0 \
    libsdl2-ttf-2.0-0 \
    libsdl2-mixer-2.0-0 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --create-home --shell /bin/sh player

WORKDIR /app

COPY --from=builder /build/bin/game /app/game
COPY assets/data/ /app/assets/data/
COPY assets/fonts/ /app/assets/fonts/
COPY assets/images/ /app/assets/images/
COPY assets/sounds/ /app/assets/sounds/

RUN chown -R player:player /app

USER player

CMD ["/app/game"]
