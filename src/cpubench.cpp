#include "cpubench.h"
#include "common.h"

#include <QElapsedTimer>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <thread>
#include <vector>

namespace CpuBench {
namespace {

constexpr int kChunk = 400000;

struct KernelOut {
    quint64 x;
    double d;
};

// Deterministische Rechenlast (Ganzzahl + Gleitkomma). Gleiche Eingabe muss auf jeder CPU
// immer dasselbe Ergebnis liefern – Abweichungen weisen auf instabile Hardware hin.
KernelOut kernel(quint64 seed, int rounds)
{
    quint64 x = seed | 1;
    double d = 1.0 + double(seed & 0xff) * 1e-3;
    for (int i = 0; i < rounds; ++i) {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        x *= 0x9E3779B97F4A7C15ULL;
        d = d * 1.0000001 + std::sqrt(d) * 1e-9 + double(x & 1023) * 1e-12;
    }
    return { x, d };
}

// Jeder Thread rechnet, bis die Zeit um ist. Rückgabe: Anzahl Runden.
quint64 spin(std::atomic_bool &cancel, int ms)
{
    QElapsedTimer t;
    t.start();
    quint64 rounds = 0, seed = 12345;
    volatile quint64 sink = 0;
    while (t.elapsed() < ms && !cancel.load()) {
        const KernelOut o = kernel(seed++, kChunk);
        sink = sink + o.x;
        rounds += kChunk;
    }
    (void)sink;
    return rounds;
}

} // namespace

double singleCore(std::atomic_bool &cancel, int ms)
{
    QElapsedTimer t;
    t.start();
    const quint64 r = spin(cancel, ms);
    const double s = std::max(0.001, t.elapsed() / 1000.0);
    return double(r) / s / 1e6 * 10.0;
}

double multiCore(std::atomic_bool &cancel, int ms, int threads)
{
    std::vector<std::thread> pool;
    std::vector<quint64> rounds(size_t(threads), 0);
    QElapsedTimer t;
    t.start();
    for (int i = 0; i < threads; ++i)
        pool.emplace_back([&, i] { rounds[size_t(i)] = spin(cancel, ms); });
    for (auto &th : pool)
        th.join();
    const double s = std::max(0.001, t.elapsed() / 1000.0);
    quint64 sum = 0;
    for (quint64 r : rounds)
        sum += r;
    return double(sum) / s / 1e6 * 10.0;
}

quint64 stress(std::atomic_bool &cancel, int ms, int threads, const Progress &prog)
{
    const KernelOut ref = kernel(777, kChunk);
    std::atomic<quint64> errors{ 0 };
    std::vector<std::thread> pool;
    QElapsedTimer t;
    t.start();
    for (int i = 0; i < threads; ++i) {
        pool.emplace_back([&] {
            while (t.elapsed() < ms && !cancel.load()) {
                const KernelOut o = kernel(777, kChunk);
                if (o.x != ref.x || std::memcmp(&o.d, &ref.d, sizeof(double)) != 0)
                    errors.fetch_add(1);
            }
        });
    }
    while (t.elapsed() < ms && !cancel.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        if (prog)
            prog(std::min(1.0, double(t.elapsed()) / double(ms)));
    }
    for (auto &th : pool)
        th.join();
    return errors.load();
}

double memoryBandwidth(std::atomic_bool &cancel)
{
    const quint64 ram = Common::totalRamBytes();
    const size_t size = size_t(std::min<quint64>(512ull << 20, std::max<quint64>(64ull << 20, ram / 16)));
    std::vector<char> a(size, 1), b(size, 2);
    QElapsedTimer t;
    t.start();
    quint64 copied = 0;
    while (t.elapsed() < 3000 && !cancel.load()) {
        std::memcpy(b.data(), a.data(), size);
        std::memcpy(a.data(), b.data(), size);
        copied += 2 * size;
    }
    const double s = std::max(0.001, t.elapsed() / 1000.0);
    return double(copied) / s / 1e9;
}

quint64 memoryPatternTest(std::atomic_bool &cancel, quint64 bytes, int passes, const Progress &prog)
{
    const quint64 ram = Common::totalRamBytes();
    bytes = std::min<quint64>(bytes, ram / 4);
    const size_t words = size_t(bytes / 8);
    if (words < 1024)
        return 0;
    std::vector<quint64> mem(words);
    quint64 errors = 0;
    const int kinds = 6;
    const int total = passes * kinds;
    int done = 0;
    for (int pass = 0; pass < passes && !cancel.load(); ++pass) {
        for (int k = 0; k < kinds && !cancel.load(); ++k) {
            auto pattern = [&](size_t i) -> quint64 {
                switch (k) {
                case 0: return 0ull;
                case 1: return ~0ull;
                case 2: return 0x5555555555555555ull;
                case 3: return 0xAAAAAAAAAAAAAAAAull;
                case 4: return quint64(i) * 0x9E3779B97F4A7C15ull;   // Adressmuster
                default: return 1ull << (i % 64);                      // wandernde Eins
                }
            };
            for (size_t i = 0; i < words; ++i)
                mem[i] = pattern(i);
            std::atomic_thread_fence(std::memory_order_seq_cst);
            const volatile quint64 *p = mem.data();
            for (size_t i = 0; i < words; ++i)
                if (p[i] != pattern(i))
                    ++errors;
            if (prog)
                prog(double(++done) / double(total));
        }
    }
    return errors;
}

} // namespace CpuBench
