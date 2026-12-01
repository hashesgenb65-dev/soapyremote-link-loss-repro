// Stand-in for what GNU Radio does: gr::block_executor's destructor (implicitly noexcept)
// deactivates the stream. The server is killed first, so the control link is dead.
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Formats.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <unistd.h>

struct Executor
{
    SoapySDR::Device *dev;
    SoapySDR::Stream *stream;
    ~Executor()
    {
        const int ret = dev->deactivateStream(stream);
        std::printf("deactivateStream() returned %d\n", ret);
    }
};

int main(int argc, char **argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0); //keep output visible even if the process aborts
    if (argc != 3) { std::fprintf(stderr, "usage: %s SERVER_PID PORT\n", argv[0]); return 2; }
    const pid_t server = pid_t(std::atoi(argv[1]));
    const std::string args = std::string("driver=remote,remote=tcp://127.0.0.1:") + argv[2] + ",remote:driver=fake";

    SoapySDR::Device *dev = SoapySDR::Device::make(args);
    SoapySDR::Stream *stream = dev->setupStream(SOAPY_SDR_RX, SOAPY_SDR_CF32);
    if (dev->activateStream(stream) != 0) { std::puts("activateStream failed"); return 3; }

    static float buf[2048];
    void *buffs[] = {buf};
    int flags = 0; long long ts = 0;
    int got = dev->readStream(stream, buffs, 1024, flags, ts, 1000000);
    std::printf("streaming works, read %d samples\n", got);

    std::puts("killing the server (dead control link)...");
    kill(server, SIGKILL);
    usleep(500000);

    { Executor e{dev, stream}; }   // destructor runs here
    std::puts("RESULT: survived, no abort");
    return 0;
}
