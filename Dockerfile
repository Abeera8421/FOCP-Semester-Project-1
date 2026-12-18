# Stage 1: Build
FROM ubuntu:24.04 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY include/ ./include/
COPY vendor/ ./vendor/
COPY src/ ./src/

RUN g++ -O2 -Wall -Wextra -std=c++20 -Iinclude -Ivendor \
    src/main.cpp src/state.cpp src/ui.cpp src/crypto.cpp \
    src/tickets.cpp src/transactions.cpp src/blockchain.cpp \
    src/persistence.cpp src/server.cpp \
    -lpthread -o ticketchain

# Stage 2: Runtime
FROM ubuntu:24.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
RUN mkdir -p /app/data
COPY --from=builder /build/ticketchain /app/ticketchain

ENV PORT=8080
ENV TICKETCHAIN_DATA_FILE=/app/data/ticketchain_data.txt

EXPOSE 8080
CMD ["./ticketchain", "--server", "8080"]
