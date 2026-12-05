#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <arisa/composition/observable.hpp>

#include "app/ui_window.hpp"
#include "network/tunnel_recovery.hpp"
#include "network/wireguard_network_policy.hpp"

namespace akira::app {
class UiDispatcher;
}

namespace akira::network {
class NetworkSettings;
class Tunnel;
}

namespace akira::network::ui {

class TunnelControl {
public:
    struct Status {
        bool configured = false;
        bool connecting = false;
        bool connected = false;
        bool bypassed = false;
        std::string address;
        std::string error;
        std::string ssid;

        friend bool operator==(const Status&, const Status&) = default;
    };

    TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel);
    TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel, app::UiWindow& window);
    TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel, app::UiWindow& window, NetworkSettings& settings);
    ~TunnelControl();

    TunnelControl(const TunnelControl&) = delete;
    TunnelControl& operator=(const TunnelControl&) = delete;

    auto view() const -> const ::arisa::composition::Observable<Status>& { return state; }

    void refresh();
    void tick();
    void connect();
    void disconnect();

private:
    using Clock = std::chrono::steady_clock;
    static constexpr auto networkInterval = std::chrono::seconds{ 2 };
    static constexpr auto endpointInterval = std::chrono::seconds{ 30 };
    enum class Work { Connect, Reconnect, CheckEndpoint };

    auto sampled(bool connecting) const -> Status;
    static auto networkFingerprint() -> std::string;
    static auto currentSsid() -> std::optional<std::string>;
    auto bypassedNow() const -> bool;
    void focusChanged(bool focused);
    auto run(Work work) -> bool;
    void disconnectTunnel();

    app::UiDispatcher& dispatcher;
    Tunnel& tunnel;
    NetworkSettings* settings = nullptr;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    std::atomic<bool> working{ false };
    std::atomic<std::uint64_t> generation{ 0 };
    std::unique_ptr<app::UiWindow::FocusWatch> focusWatch;
    TunnelRecovery recovery;
    WireGuardNetworkPolicy networkPolicy;
    Clock::time_point nextNetworkSample{};
    Clock::time_point nextEndpointSample{};
    bool networkBypassed = false;
    std::string observedSsid;
    ::arisa::composition::Observable<Status> state;
};

}
