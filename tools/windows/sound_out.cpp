// Records what the computer plays (its own output, never a microphone), to check what a screen reader says.
//     sound_out.exe quiet             ends with 0 when nothing has played for 5 seconds, else 1
//     sound_out.exe <file.wav> <s>    records so many seconds, mono, 16 bit
#include <windows.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#pragma comment(lib, "ole32")

int main(int n, char** a)
{
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* all = nullptr;
    IMMDevice* d = nullptr;
    if (n < 2 || FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&all))) || FAILED(all->GetDefaultAudioEndpoint(eRender, eConsole, &d))) { puts("no sound device"); return 2; }
    if (!strcmp(a[1], "quiet"))
    {
        IAudioMeterInformation* m = nullptr;
        d->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&m));
        float most = 0;
        for (int i = 0; i < 100 && m; i++, Sleep(50)) { float p = 0; m->GetPeakValue(&p); if (p > most) most = p; }
        printf("loudest %f\n", most);
        return most > 0.0001f;
    }
    IAudioClient* c = nullptr;
    IAudioCaptureClient* in = nullptr;
    WAVEFORMATEX* f = nullptr;
    if (FAILED(d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&c))) || FAILED(c->GetMixFormat(&f))
        || FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 10000000, 0, f, nullptr)) || FAILED(c->GetService(IID_PPV_ARGS(&in)))) { puts("cannot record"); return 3; }
    const int rate = int(f->nSamplesPerSec), channels = f->nChannels;
    const long long total = 1LL * rate * atoi(a[2]);
    std::vector<short> out(std::size_t(total), 0); // nothing comes while nothing plays: the place comes from the clock
    c->Start();
    ULONGLONG begun = GetTickCount64();
    long long at = 0;
    while (GetTickCount64() - begun < ULONGLONG(atoi(a[2])) * 1000)
    {
        Sleep(10);
        UINT32 frames = 0;
        while (SUCCEEDED(in->GetNextPacketSize(&frames)) && frames)
        {
            BYTE* b = nullptr;
            DWORD flags = 0;
            if (FAILED(in->GetBuffer(&b, &frames, &flags, nullptr, nullptr))) break;
            long long now = (long long)(GetTickCount64() - begun) * rate / 1000 - frames;
            if (now > at + rate / 5) at = now;
            for (UINT32 i = 0; i < frames && at < total; i++, at++)
            {
                float v = 0;
                for (int k = 0; k < channels && !(flags & AUDCLNT_BUFFERFLAGS_SILENT); k++) v += reinterpret_cast<float*>(b)[i * channels + k] / channels;
                out[std::size_t(at)] = short(32767 * (v > 1 ? 1 : v < -1 ? -1 : v));
            }
            in->ReleaseBuffer(frames);
        }
    }
    FILE* w = fopen(a[1], "wb");
    if (!w) return 4;
    auto u4 = [&](unsigned v) { fwrite(&v, 4, 1, w); };
    auto u2 = [&](unsigned short v) { fwrite(&v, 2, 1, w); };
    unsigned bytes = unsigned(out.size() * 2);
    fwrite("RIFF", 1, 4, w); u4(36 + bytes); fwrite("WAVEfmt ", 1, 8, w); u4(16); u2(1); u2(1); u4(rate); u4(rate * 2); u2(2); u2(16); fwrite("data", 1, 4, w); u4(bytes);
    fwrite(out.data(), 2, out.size(), w);
    fclose(w);
    return 0;
}
