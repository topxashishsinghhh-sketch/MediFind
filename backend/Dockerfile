FROM gcc:13 as builder

WORKDIR /build

RUN apt-get update && apt-get install -y \
    cmake \
    libssl-dev \
    libargon2-0-dev \
    libsqlite3-dev \
    make \
    && rm -rf /var/lib/apt/lists/*

COPY . .

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --config Release -j$(nproc)

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y \
    libssl3 \
    libargon2-1 \
    libsqlite3-0 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /build/build/bin/medifind-server /app/medifind-server

EXPOSE 8080

CMD ["./medifind-server"]
