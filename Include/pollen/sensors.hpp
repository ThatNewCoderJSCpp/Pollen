#ifndef POLLEN_SENSORS_HPP
#define POLLEN_SENSORS_HPP

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace pollen {

struct SensorSnapshot {
    std::optional<double> cpu_percent;
    std::optional<double> cpu_mhz;
    std::optional<double> cpu_temp;
    std::string cpu_name;
    unsigned cpu_threads = 0;

    std::optional<double> ram_total;
    std::optional<double> ram_used;
    std::optional<double> ram_app;
    std::optional<double> ram_vrchat;

    std::string gpu_name;
    std::string gpu_source;
    std::optional<double> gpu_percent;
    std::optional<double> gpu_temp;
    std::optional<double> gpu_mhz;

    std::optional<double> vram_total;
    std::optional<double> vram_used;
    std::optional<double> vram_app;
    std::optional<double> vram_vrchat;

    std::optional<double> cpu_watts;
    std::optional<double> cpu_watts_limit;
    std::string cpu_power_source;
    std::optional<double> gpu_watts;
    std::optional<double> gpu_watts_limit;
    std::string gpu_power_source;
    double cpu_energy = 0.0;
    double gpu_energy = 0.0;
    double energy_seconds = 0.0;

    bool battery_present = false;
    std::optional<double> battery_percent;
    std::string battery_state;
    std::optional<double> battery_watts;
    std::optional<double> battery_seconds;
    std::optional<bool> on_ac;

    std::optional<double> uptime;
    bool vrchat_running = false;
    std::string notes;
    std::string cpu_temp_help;
    std::string gpu_temp_help;
    std::string cpu_power_help;
    std::string gpu_power_help;
};

class Sampler {
public:
    explicit Sampler(std::filesystem::path root = "/");
    ~Sampler();

    Sampler(const Sampler&) = delete;
    Sampler& operator=(const Sampler&) = delete;

    void sample(SensorSnapshot& out);

    struct Impl;

private:
    std::unique_ptr<Impl> m;
};

class Sensors {
public:
    Sensors();
    ~Sensors();

    Sensors(const Sensors&) = delete;
    Sensors& operator=(const Sensors&) = delete;

    void start(double interval_seconds = 1.0);
    void stop();
    SensorSnapshot snapshot() const;
    SensorSnapshot sample_now();

private:
    void run();

    Sampler m_sampler;
    mutable std::mutex m_mutex;
    std::condition_variable m_wake;
    std::thread m_thread;
    std::atomic<bool> m_running{ false };
    double m_interval = 1.0;
    SensorSnapshot m_snapshot;
    std::chrono::steady_clock::time_point m_last_sample;
    bool m_sampled = false;
};

void add_energy(SensorSnapshot& now, const SensorSnapshot& before, double seconds);

namespace linux_sensors {

struct CpuTimes {
    std::uint64_t idle = 0;
    std::uint64_t total = 0;
};

std::optional<CpuTimes> read_cpu_times(const std::filesystem::path& root);
std::string read_cpu_name(const std::filesystem::path& root);
std::optional<double> read_cpu_mhz(const std::filesystem::path& root);
std::optional<double> read_cpu_temp(const std::filesystem::path& root);
std::optional<double> read_process_rss(const std::filesystem::path& root, long pid);
long find_process(const std::filesystem::path& root, const std::string& comm);
std::string pci_name(const std::filesystem::path& root, unsigned vendor, unsigned device);
std::optional<double> fdinfo_vram(const std::filesystem::path& root, long pid, const std::string& pci_slot);

struct DrmGpu {
    std::filesystem::path device;
    std::string slot;
    unsigned vendor = 0;
    unsigned device_id = 0;
    std::optional<double> vram_total;
    std::optional<double> vram_used;
    std::optional<double> busy;
    std::optional<double> temp;
    std::optional<double> mhz;
};

std::optional<DrmGpu> read_drm_gpu(const std::filesystem::path& root);

struct EnergyCounter {
    std::filesystem::path path;
    double max_range = 0.0;
};

struct CpuPower {
    std::vector<EnergyCounter> counters;
    std::optional<double> limit;
    std::optional<double> watts;
    std::string source;
    bool blocked = false;
};

CpuPower find_cpu_power(const std::filesystem::path& root);
std::optional<double> read_microjoules(const std::filesystem::path& path);

struct GpuPower {
    std::optional<double> watts;
    std::optional<double> limit;
    std::optional<double> microjoules;
};

GpuPower read_gpu_power(const std::filesystem::path& device);

struct Battery {
    bool present = false;
    std::optional<double> percent;
    std::string state;
    std::optional<double> watts;
    std::optional<double> seconds;
    std::optional<bool> on_ac;
};

Battery read_battery(const std::filesystem::path& root);

class EnergyRate {
public:
    std::optional<double> update(double microjoules, double max_range, std::chrono::steady_clock::time_point now);
    void reset() { m_have = false; }

private:
    double m_last = 0.0;
    std::chrono::steady_clock::time_point m_when;
    bool m_have = false;
};

} // namespace linux_sensors

} // namespace pollen

#endif // POLLEN_SENSORS_HPP
