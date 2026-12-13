# CI's AppImage build environment (.github/workflows/build.yml, the appimage
# job): Ubuntu 22.04 (the oldest LTS in standard support: the AppImage
# needs the glibc it was built against or a newer one) with apt.llvm.org's
# clang 18 and lld, SDL2, libepoxy and OpenSSL (linked statically into
# the online match's transport, libdatachannel fetched), for trying the job here
# (docs/PORT.md, "Packages"):
#   podman build -t futuretanksr-ci-linux -f port/tools/ci/linux.Containerfile port/tools/ci
#   podman build --arch arm64 -t futuretanksr-ci-linux-arm64 -f port/tools/ci/linux.Containerfile port/tools/ci
# Keep it the same as the appimage job's "Install tools".  After Fuse64's.
FROM docker.io/library/ubuntu:22.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y cmake ninja-build pkg-config \
        libsdl2-dev libepoxy-dev libx11-dev libssl-dev git file python3 curl lsb-release wget software-properties-common gnupg
RUN curl -sSLfo /llvm.sh https://apt.llvm.org/llvm.sh && bash /llvm.sh 18
ENV PATH=/usr/lib/llvm-18/bin:$PATH
