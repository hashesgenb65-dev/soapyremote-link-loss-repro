# SoapyRemote dead-link abort: hardware-free reproduction

Reproduces the crash reported in gqrx-sdr/gqrx#1445 without any SDR hardware, and compares
SoapyRemote 0.5.3 (before the fix) with 0.5.4 (after pothosware/SoapyRemote#112).

How it works:
- `fake_device.cpp` is a tiny SoapySDR driver ("fake") that streams silence.
- SoapySDRServer serves it; `repro.cpp` connects through SoapyRemote, streams, then the server is killed.
- `repro.cpp` then calls `deactivateStream()` from a destructor, which is implicitly `noexcept`,
  the same place `gr::block_executor::~block_executor()` calls it in GNU Radio.

Run: `./run_repro.sh` (uses sudo once to install build dependencies; `SKIP_DEPS=1` skips that).
Expected: 0.5.3 aborts with `terminate called after throwing an instance of 'std::runtime_error'`
(exit 134); 0.5.4 logs an error, `deactivateStream()` returns -2, and the process survives.
