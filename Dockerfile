FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential ca-certificates curl libx11-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY Makefile ./
RUN make deps
COPY src ./src
COPY tests ./tests
RUN make all test

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    xvfb x11vnc novnc websockify libgl1-mesa-dri libglx-mesa0 libgl1 \
    libx11-6 libxrandr2 libxinerama1 libxcursor1 libxi6 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --create-home --uid 10001 piper \
    && install -d -o piper -g piper /data
COPY --from=build /src/build/piper /src/build/check /usr/local/bin/
COPY --chmod=755 docker/play.sh /usr/local/bin/play
ENV DISPLAY=:99 LIBGL_ALWAYS_SOFTWARE=1
WORKDIR /data
USER piper
EXPOSE 6080
CMD ["play"]
