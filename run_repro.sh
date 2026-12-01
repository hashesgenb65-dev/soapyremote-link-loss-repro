#!/usr/bin/env bash
# Hardware-free reproduction of gqrx-sdr/gqrx#1445.
#
# A fake SoapySDR driver is served over SoapyRemote. A client streams from it, the server is
# killed (dead control link), and the stream is then deactivated from a noexcept destructor,
# which is what gr::block_executor does. The client side is built twice:
#   SoapyRemote 0.5.3 (before the fix)  and  SoapyRemote 0.5.4 (after the fix).
#
# Usage:  ./run_repro.sh            (installs build dependencies with sudo)
#         SKIP_DEPS=1 ./run_repro.sh (skip the apt step)
set -euo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
work="$here/work"
port=55132
mkdir -p "$work/empty-root"

if [ "${SKIP_DEPS:-0}" != "1" ]; then
    sudo apt-get install -y build-essential cmake git libsoapysdr-dev
fi

for v in 0.5.3 0.5.4; do
    if [ ! -x "$work/prefix-$v/bin/SoapySDRServer" ]; then
        echo ">> building SoapyRemote $v"
        rm -rf "$work/src-$v" "$work/build-$v"
        git clone -q --depth 1 --branch "soapy-remote-$v" https://github.com/pothosware/SoapyRemote "$work/src-$v"
        cmake -S "$work/src-$v" -B "$work/build-$v" -DCMAKE_BUILD_TYPE=Release -DENABLE_AVAHI=OFF \
              -DCMAKE_INSTALL_PREFIX="$work/prefix-$v" >/dev/null
        cmake --build "$work/build-$v" -j"$(nproc)" >/dev/null
        cmake --install "$work/build-$v" >/dev/null
    fi
done

echo ">> building the fake driver and the test client"
mkdir -p "$work/fakemod"
g++ -std=c++17 -shared -fPIC "$here/fake_device.cpp" -o "$work/fakemod/libfakeSupport.so" -lSoapySDR
g++ -std=c++17 "$here/repro.cpp" -o "$work/repro" -lSoapySDR -pthread

# SOAPY_SDR_ROOT points at an empty directory so a system-wide SoapyRemote module can
# never be loaded instead of the version being tested.
run_client() {
    local v="$1"
    SOAPY_SDR_ROOT="$work/empty-root" SOAPY_SDR_PLUGIN_PATH="$work/fakemod" \
        "$work/prefix-0.5.4/bin/SoapySDRServer" --bind="tcp://127.0.0.1:$port" >"$work/server-$v.log" 2>&1 &
    local server=$!
    sleep 2
    set +e
    SOAPY_SDR_ROOT="$work/empty-root" SOAPY_SDR_PLUGIN_PATH="$work/prefix-$v/lib/SoapySDR/modules0.8" \
        "$work/repro" "$server" "$port" >"$work/client-$v.log" 2>&1
    CODE=$?
    set -e
    kill "$server" 2>/dev/null || true
    wait "$server" 2>/dev/null || true
}

declare -A result
for v in 0.5.3 0.5.4; do
    echo
    echo "=== client using SoapyRemote $v ==="
    run_client "$v"
    grep -vE "^\[INFO\]|StreamEndpoint resize" "$work/client-$v.log" | sed 's/\x1b\[[0-9;]*m//g' || true
    echo "exit code: $CODE"
    result[$v]=$CODE
done

echo
echo "================ summary ================"
for v in 0.5.3 0.5.4; do
    if [ "${result[$v]}" = "0" ]; then s="survived (no abort)"; else s="ABORTED (exit ${result[$v]})"; fi
    echo "SoapyRemote $v: $s"
done
