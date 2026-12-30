#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <random>
#include <thread>
#include <vector>

struct OnlineStats {
    std::uint64_t n = 0;
    double mean = 0.0;
    double m2 = 0.0;

    void push(double x) noexcept {
        ++n;
        const double delta = x - mean;
        mean += delta / static_cast<double>(n);
        const double delta2 = x - mean;
        m2 += delta * delta2;
    }

    void merge(const OnlineStats& other) noexcept {
        if (other.n == 0) return;
        if (n == 0) {
            *this = other;
            return;
        }
        const double total_n = static_cast<double>(n + other.n);
        const double delta = other.mean - mean;
        const double new_mean = mean + delta * (static_cast<double>(other.n) / total_n);
        const double weight = (static_cast<double>(n) * static_cast<double>(other.n)) / total_n;
        m2 = m2 + other.m2 + delta * delta * weight;
        mean = new_mean;
        n += other.n;
    }

    [[nodiscard]] double variance() const noexcept {
        return (n > 1) ? (m2 / static_cast<double>(n - 1)) : 0.0;
    }

    [[nodiscard]] double std_error() const noexcept {
        return (n > 1) ? std::sqrt(variance() / static_cast<double>(n)) : 0.0;
    }
};

struct alignas(64) WorkerResult {
    OnlineStats stats;
};

template <typename URBG>
[[nodiscard]] inline double run_single_trial(
    URBG& rng,
    std::uniform_real_distribution<double>& dist
) noexcept {
    const double x = dist(rng);
    const double y = dist(rng);
    const double inside = static_cast<double>((x * x + y * y) <= 1.0);
    return 4.0 * inside;
}

[[nodiscard]] OnlineStats simulate_pi_parallel(
    std::uint64_t total_trials,
    std::uint64_t base_seed,
    unsigned num_threads
) {
    num_threads = std::max(1u, num_threads);
    std::vector<WorkerResult> results(num_threads);
    std::vector<std::thread> threads;
    threads.reserve(num_threads);

    const std::uint64_t base_chunk = total_trials / num_threads;
    const std::uint64_t remainder = total_trials % num_threads;

    for (unsigned t = 0; t < num_threads; ++t) {
        const std::uint64_t trials_for_worker = base_chunk + (t < remainder ? 1ULL : 0ULL);

        threads.emplace_back([&, t, trials_for_worker]() {
            std::seed_seq seq{
                static_cast<std::uint32_t>(base_seed & 0xFFFFFFFFULL),
                static_cast<std::uint32_t>(base_seed >> 32),
                t,
                0x9E3779B9U
            };
            std::mt19937_64 rng(seq);
            std::uniform_real_distribution<double> dist(0.0, 1.0);

            OnlineStats local_stats;
            for (std::uint64_t i = 0; i < trials_for_worker; ++i) {
                local_stats.push(run_single_trial(rng, dist));
            }
            results[t].stats = local_stats;
        });
    }

    for (auto& th : threads) {
        th.join();
    }

    OnlineStats combined;
    for (const auto& r : results) {
        combined.merge(r.stats);
    }
    return combined;
}

int main() {
    constexpr std::uint64_t kTrials = 50'000'000ULL;
    constexpr std::uint64_t kSeed = 42ULL;
    const unsigned threads = std::max(1u, std::thread::hardware_concurrency());

    const OnlineStats res = simulate_pi_parallel(kTrials, kSeed, threads);
    const double exact_pi = std::numbers::pi;
    const double abs_error = std::abs(res.mean - exact_pi);

    std::cout << std::fixed << std::setprecision(8);
    std::cout << "Trials:      " << res.n << "\n";
    std::cout << "Estimate:    " << res.mean << "\n";
    std::cout << "True pi:     " << exact_pi << "\n";
    std::cout << "Abs error:   " << abs_error << "\n";
    std::cout << "Std error:   " << res.std_error() << "\n";
    return 0;
}
