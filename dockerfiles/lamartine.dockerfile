# Copyright (c) 2026 Cromulence
# Uses environmental variables (ENV): 
#   - VARIANT - specifies the directory of the desired build
#   - VCPKG_OVERLAY_TRIPLETS - specifies directory to look for target triplets
#   - VCPKG_OVERLAY_PORTS - specifies location to search ports (takes precedence over vcpkg repo)
#   - TOOLCHAIN_FILE - specifies toolchain path and file
#   - TRIPLET - specifies the triplet to use for the cmake configuration
#   - VCPKG_ROOT - specifies the root of the vcpkg install location and other contents

# 1/2: Build
FROM ubuntu:24.04 AS build

# Accept .env file variables
ARG VARIANT
ENV VCPKG_OVERLAY_TRIPLETS=/opt/vcpkg-overlays/triplets
ENV VCPKG_OVERLAY_PORTS=/opt/vcpkg-overlays/ports
ENV TRIPLET=x64-linux
ENV VCPKG_ROOT=/opt/vcpkg
ENV TOOLCHAIN_FILE=/opt/toolchains/toolchain.cmake

# Disable interactive prompts during package installs
ENV DEBIAN_FRONTEND=noninteractive

# Install build tools
RUN apt-get update && \
    apt-get install -y \
        clang \
        lld \
        cmake \
        ninja-build \
        git \
        make \
        wget \
        curl \
        zip \
        unzip \
        time \
        ca-certificates \
        pkg-config \
        autoconf libtool \
        && \
    apt-get clean && \
    rm -rf /var/lib/apt/lists/*

# Install vcpkg
ENV PATH="${VCPKG_ROOT}:${PATH}"

RUN git clone --depth 1 --branch 2025.03.19 https://github.com/microsoft/vcpkg.git ${VCPKG_ROOT} && \
    ${VCPKG_ROOT}/bootstrap-vcpkg.sh -disableMetrics

# Copy over required files
COPY variant-builds/${VARIANT}/vcpkg-overlays/ports ${VCPKG_OVERLAY_PORTS}
COPY variant-builds/${VARIANT}/vcpkg.json variant-builds/${VARIANT}/CMakeLists.txt /src/lamartine/
COPY variant-builds/${VARIANT}/src/ /src/lamartine/src/
COPY variant-builds/${VARIANT}/share /opt/tempshare/
COPY toolchains/toolchain.cmake ${TOOLCHAIN_FILE}
COPY vcpkg-triplets/x64-linux.cmake ${VCPKG_OVERLAY_TRIPLETS}/x64-linux.cmake
COPY dependencies/ /challenge/dependencies


RUN echo $TOOLCHAIN_FILE && echo $TRIPLET && echo $VCPKG_OVERLAY_PORTS && echo $VCPKG_OVERLAY_TRIPLETS

# Build project
RUN cmake -S /src/lamartine -B /build \
    -DCMAKE_TOOLCHAIN_FILE=${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE=${TOOLCHAIN_FILE} \
    -DVCPKG_OVERLAY_PORTS=${VCPKG_OVERLAY_PORTS} \
    -DVCPKG_TARGET_TRIPLET=${TRIPLET} \
    -DCMAKE_BUILD_TYPE=Release && \
    cmake --build /build --target lamartine --verbose

# 2/2: Run
FROM ubuntu:24.04 AS runtime

RUN useradd -m user

ENV CHALLENGE_BINARY="/opt/lamartine/bin/lamartine"

# Copy over build files
COPY --from=build /build/lamartine /opt/lamartine/bin/lamartine
COPY --from=build /build /challenge/build
COPY --from=build /opt/vcpkg/buildtrees /challenge/buildtrees
COPY --from=build /opt/vcpkg/packages /challenge/packages
COPY --from=build /opt/tempshare /opt/lamartine/share/lamartine

RUN chown -R user:user /challenge /opt/lamartine

CMD ["/opt/lamartine/bin/lamartine"]
