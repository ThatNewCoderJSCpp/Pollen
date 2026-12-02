#include "pollen/sensors.hpp"

namespace pollen {

Sensors::Sensors() = default;

Sensors::~Sensors() {
    stop();
}

void Sensors::start(double interval_seconds) {
    if (m_running.exchange(true)) return;
    m_interval = interval_seconds < 0.25 ? 0.25 : interval_seconds;
    m_thread = std::thread([this] { run(); });
}

void Sensors::stop() {
    if (!m_running.exchange(false)) return;
    m_wake.notify_all();
    if (m_thread.joinable()) m_thread.join();
}

SensorSnapshot Sensors::snapshot() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_snapshot;
}

SensorSnapshot Sensors::sample_now() {
    SensorSnapshot s;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        s = m_snapshot;
    }
    const SensorSnapshot before = s;
    m_sampler.sample(s);
    const auto now = std::chrono::steady_clock::now();
    const double seconds = m_sampled ? std::chrono::duration<double>(now - m_last_sample).count() : 0.0;
    add_energy(s, before, seconds);
    m_last_sample = now;
    m_sampled = true;
    std::lock_guard<std::mutex> lock(m_mutex);
    m_snapshot = s;
    return s;
}

void add_energy(SensorSnapshot& now, const SensorSnapshot& before, double seconds) {
    now.cpu_energy = before.cpu_energy;
    now.gpu_energy = before.gpu_energy;
    now.energy_seconds = before.energy_seconds;
    if (!(seconds > 0.0) || seconds > 30.0) return;
    if (!now.cpu_watts && !now.gpu_watts) return;
    if (now.cpu_watts) now.cpu_energy += *now.cpu_watts * seconds;
    if (now.gpu_watts) now.gpu_energy += *now.gpu_watts * seconds;
    now.energy_seconds += seconds;
}

void Sensors::run() {
    while (m_running.load()) {
        sample_now();
        std::unique_lock<std::mutex> lock(m_mutex);
        m_wake.wait_for(lock, std::chrono::duration<double>(m_interval), [this] { return !m_running.load(); });
    }
}

} // namespace pollen
