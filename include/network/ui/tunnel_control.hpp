#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <memory>
#include <string>

#include <arisa/composition/observable.hpp>

#include "app/ui_window.hpp"
#include "network/tunnel_recovery.hpp"

namespace akira::app {
class UiDispatcher;
}

namespace akira::network {
class Tunnel;
}

namespace akira::network::ui {

class TunnelControl {
public:
    struct Status {
        bool configured = false;
        bool connecting = false;
        bool connected = false;
        std::string address;
        std::string error;

        friend bool operator==(const Status&, const Status&) = default;
    };

    TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel);
    TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel, app::UiWindow& window);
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
    void focusChanged(bool focused);
    void run(Work work);

    app::UiDispatcher& dispatcher;
    Tunnel& tunnel;
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
    std::atomic<bool> working{ false };
    std::atomic<std::uint64_t> generation{ 0 };
    std::unique_ptr<app::UiWindow::FocusWatch> focusWatch;
    TunnelRecovery recovery;
    Clock::time_point nextNetworkSample{};
    Clock::time_point nextEndpointSample{};
    ::arisa::composition::Observable<Status> state;
};

}
