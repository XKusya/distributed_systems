FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    gfortran \
    git \
    wget \
    curl \
    libhwloc-dev \
    libevent-dev \
    libz-dev \
    ca-certificates \
    python3 \
    flex \
    bison \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt

RUN curl --fail --silent --show-error --location \
        https://download.open-mpi.org/release/open-mpi/v5.0/openmpi-5.0.9.tar.gz \
        --output openmpi-5.0.9.tar.gz && \
    echo 'be35ac3aae68609dedf56a3c6480cb1b0af9ae40b98cc83ef27bc859084a9aa8  openmpi-5.0.9.tar.gz' | sha256sum -c - && \
    tar -xzf openmpi-5.0.9.tar.gz && \
    rm openmpi-5.0.9.tar.gz && \
    cd openmpi-5.0.9 && \
    ./configure --prefix=/opt/ompi-ulfm \
        --with-ft=ulfm \
        --enable-io-romio \
        --enable-debug \
        CFLAGS="-O2" \
        CXXFLAGS="-O2" \
        FCFLAGS="-O2" && \
    make -j"$(nproc)" && \
    make install && \
    echo /opt/ompi-ulfm/lib > /etc/ld.so.conf.d/openmpi.conf && \
    ldconfig && \
    rm -rf /opt/openmpi-5.0.9

ENV PATH="/opt/ompi-ulfm/bin:${PATH}"
WORKDIR /workspace
