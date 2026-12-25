FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    libx11-dev \
    libxrandr-dev \
    libxcursor-dev \
    libxi-dev \
    libudev-dev \
    libgl1-mesa-dev \
    libfreetype-dev \
    && rm -rf /var/lib/apt/lists/*

# Сборка SFML3
RUN git clone --depth 1 --branch 3.0.0 https://github.com/SFML/SFML.git /tmp/sfml && \
    cmake -S /tmp/sfml -B /tmp/sfml/build -DBUILD_SHARED_LIBS=ON -DSFML_BUILD_AUDIO=OFF && \
    cmake --build /tmp/sfml/build --target install -j$(nproc) && \
    ldconfig && \
    rm -rf /tmp/sfml

WORKDIR /app
COPY . .

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build -j$(nproc)

CMD ["./build/evo-vision-sim"]
