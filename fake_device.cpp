// A hardware-free SoapySDR driver ("fake") that streams silence, so SoapyRemote can serve it.
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Registry.hpp>
#include <SoapySDR/Formats.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <thread>

class FakeDevice : public SoapySDR::Device
{
public:
    std::string getDriverKey(void) const override { return "fake"; }
    std::string getHardwareKey(void) const override { return "fake"; }
    size_t getNumChannels(const int) const override { return 1; }
    std::vector<std::string> getStreamFormats(const int, const size_t) const override { return {SOAPY_SDR_CF32}; }
    std::string getNativeStreamFormat(const int, const size_t, double &fullScale) const override { fullScale = 1.0; return SOAPY_SDR_CF32; }
    SoapySDR::Stream *setupStream(const int, const std::string &, const std::vector<size_t> &, const SoapySDR::Kwargs &) override { return (SoapySDR::Stream *)this; }
    void closeStream(SoapySDR::Stream *) override {}
    size_t getStreamMTU(SoapySDR::Stream *) const override { return 1024; }
    int activateStream(SoapySDR::Stream *, const int, const long long, const size_t) override { return 0; }
    int deactivateStream(SoapySDR::Stream *, const int, const long long) override { return 0; }
    int readStream(SoapySDR::Stream *, void *const *buffs, const size_t numElems, int &flags, long long &, const long) override
    {
        const size_t n = std::min<size_t>(numElems, 1024);
        std::memset(buffs[0], 0, n * 2 * sizeof(float));
        flags = 0;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return int(n);
    }
};

static SoapySDR::KwargsList findFake(const SoapySDR::Kwargs &)
{
    SoapySDR::Kwargs args;
    args["driver"] = "fake";
    args["label"] = "fake silence source";
    return SoapySDR::KwargsList(1, args);
}
static SoapySDR::Device *makeFake(const SoapySDR::Kwargs &) { return new FakeDevice(); }
static SoapySDR::Registry registerFake("fake", &findFake, &makeFake, SOAPY_SDR_ABI_VERSION);
