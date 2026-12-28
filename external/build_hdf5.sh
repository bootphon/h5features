#!/bin/sh
# Build and install the HDF5 C library with zlib support, to be bundled in the
# wheels on Linux and macOS. Usage: build_hdf5.sh <install prefix>
set -eu

HDF5_VERSION=2.3.1
HDF5_SHA256=83775fe2e37f50d49ad4b18a60a86158fe2641b2473cb209206f8da042aa86bc

prefix=$1
workdir=$(mktemp -d)
trap 'rm -rf "$workdir"' EXIT
cd "$workdir"

curl -fsSL --retry 5 -o hdf5.tar.gz \
  "https://github.com/HDFGroup/hdf5/releases/download/$HDF5_VERSION/hdf5-$HDF5_VERSION.tar.gz"
if command -v sha256sum >/dev/null; then
  echo "$HDF5_SHA256  hdf5.tar.gz" | sha256sum -c -
else
  echo "$HDF5_SHA256  hdf5.tar.gz" | shasum -a 256 -c -
fi
tar -xzf hdf5.tar.gz

# On macOS the install name must be absolute for delocate to find the library
cmake -S "hdf5-$HDF5_VERSION" -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$prefix" \
  -DCMAKE_INSTALL_LIBDIR=lib \
  -DCMAKE_INSTALL_NAME_DIR="$prefix/lib" \
  -DHDF5_BUILD_WITH_INSTALL_NAME=ON \
  -DBUILD_SHARED_LIBS=ON \
  -DBUILD_STATIC_LIBS=OFF \
  -DBUILD_TESTING=OFF \
  -DHDF5_BUILD_CPP_LIB=OFF \
  -DHDF5_BUILD_HL_LIB=OFF \
  -DHDF5_BUILD_TOOLS=OFF \
  -DHDF5_BUILD_EXAMPLES=OFF \
  -DHDF5_ENABLE_ZLIB_SUPPORT=ON \
  -DHDF5_ENABLE_SZIP_SUPPORT=OFF
cmake --build build --parallel "$(getconf _NPROCESSORS_ONLN)"
cmake --install build --strip
