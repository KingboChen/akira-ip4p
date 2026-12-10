#include "network/ui/tunnel_control.hpp"

#include <algorithm>
#include <format>

#include "app/ui_dispatcher.hpp"
#include "network/network_settings.hpp"
#include "network/tunnel.hpp"

#ifdef __SWITCH__
#include <switch.h>
#endif

namespace akira::network::ui {

TunnelControl::TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel)
    : dispatcher(dispatcher)
    , tunnel(tunnel)
    , state(sampled(false))
{
}

TunnelControl::TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel, app::UiWindow& window)
    : dispatcher(dispatcher)
    , tunnel(tunnel)
    , state(sampled(false))
{
    focusWatch = window.watchFocus([this](bool focused) { focusChanged(focused); });
}

TunnelControl::TunnelControl(app::UiDispatcher& dispatcher, Tunnel& tunnel, app::UiWindow& window, NetworkSettings& settings)
    : dispatcher(dispatcher)
    , tunnel(tunnel)
    , settings(&settings)
    , state(sampled(false))
{
    focusWatch = window.watchFocus([this](bool focused) { focusChanged(focused); });
}

TunnelControl::~TunnelControl()
{
    alive->store(false);
    focusWatch.reset();
}

auto TunnelControl::sampled(bool connecting) const -> Status
{
    const bool up = tunnel.connected();
    return Status{
        .configured = tunnel.configured(),
        .connecting = connecting,
        .connected = up,
        .bypassed = networkBypassed,
        .address = up ? tunnel.address() : std::string(),
        .error = up ? std::string() : tunnel.lastError(),
        .ssid = observedSsid,
    };
}

auto TunnelControl::networkFingerprint() -> std::string
{
#ifdef __SWITCH__
    u32 address = 0;
    u32 mask = 0;
    u32 gateway = 0;
    u32 primaryDns = 0;
    u32 secondaryDns = 0;
    if (R_FAILED(nifmGetCurrentIpConfigInfo(&address, &mask, &gateway, &primaryDns, &secondaryDns)) || address == 0)
        return {};
    return std::format("{}:{}:{}:{}", address, gateway, primaryDns, secondaryDns);
#else
    return "host-network";
#endif
}

auto TunnelControl::currentSsid() -> std::optional<std::string>
{
#ifdef __SWITCH__
    NifmNetworkProfileData profile = {};
    if (R_FAILED(nifmGetCurrentNetworkProfile(&profile)))
        return std::nullopt;
    const auto& wireless = profile.wireless_setting_data;
    const auto length = std::min<std::size_t>(wireless.ssid_len, sizeof(wireless.ssid));
    return std::string(reinterpret_cast<const char*>(wireless.ssid), length);
#else
    return std::nullopt;
#endif
}

auto TunnelControl::bypassedNow() const -> bool
{
    if (!settings || settings->wireGuardBypassSsid().empty())
        return false;
    const auto ssid = currentSsid();
    return ssid && *ssid == settings->wireGuardBypassSsid();
}

void TunnelControl::refresh()
{
    state.set(sampled(state.get().connecting));
}

void TunnelControl::focusChanged(bool focused)
{
    if (bypassedNow())
    {
        recovery.observeFocus(focused, false);
        return;
    }
    const Status status = state.get();
    const bool wanted = status.connected || status.connecting || (settings && networkPolicy.automaticPending);
    if (recovery.observeFocus(focused, wanted) == TunnelRecovery::Action::Reconnect)
        run(Work::Reconnect);
}

void TunnelControl::tick()
{
    const auto now = Clock::now();
    if (now >= nextNetworkSample)
    {
        nextNetworkSample = now + networkInterval;
        const std::string fingerprint = networkFingerprint();
        refresh();
        const Status status = state.get();
        bool policyConnect = false;
        bool policyDisconnect = false;
        if (settings)
        {
            WireGuardNetworkPolicy::Observation observed{
                .ssid = currentSsid(),
                .bypassSsid = settings->wireGuardBypassSsid(),
                .networkReady = !fingerprint.empty(),
                .configured = status.configured,
                .tunnelActive = status.connected || status.connecting,
            };
            networkBypassed = observed.ssid && !observed.bypassSsid.empty() && *observed.ssid == observed.bypassSsid;
            observedSsid = observed.ssid.value_or("");
            const auto action = networkPolicy.observe(observed);
            policyConnect = action == WireGuardNetworkPolicy::Action::Connect;
            policyDisconnect = action == WireGuardNetworkPolicy::Action::Disconnect;
        }

        if (policyDisconnect)
        {
            disconnectTunnel();
            recovery.observeNetwork(fingerprint, false);
        }
        else
        {
            const bool wanted = status.connected || status.connecting || policyConnect || networkPolicy.automaticPending;
            const bool reconnect = recovery.observeNetwork(fingerprint, wanted) == TunnelRecovery::Action::Reconnect;
            if (policyConnect)
            {
                if (!run(Work::Connect))
                    networkPolicy.deferConnect();
            }
            else if (reconnect)
            {
                run(Work::Reconnect);
            }
            else
            {
                state.set(sampled(status.connecting));
            }
        }
    }

    if (now >= nextEndpointSample && state.get().connected && !networkBypassed && !working.load())
    {
        nextEndpointSample = now + endpointInterval;
        run(Work::CheckEndpoint);
    }
}

auto TunnelControl::run(Work work) -> bool
{
    if (work != Work::CheckEndpoint && bypassedNow())
        return false;
    if (working.exchange(true))
        return false;
    const std::uint64_t ticket = generation.fetch_add(1) + 1;
    state.set(sampled(work != Work::CheckEndpoint));
    dispatcher.runOnWorker([this, &ui = dispatcher, &link = tunnel, guard = alive, work, ticket] {
        bool up = link.connected();
        bool attempted = work != Work::CheckEndpoint;
        if (work == Work::CheckEndpoint && up && ticket == generation.load() && link.endpointChanged())
            attempted = true;

        if (attempted && ticket == generation.load())
        {
            if (work != Work::Connect || up)
                link.disconnect();
            up = link.connect();
        }
        if (!guard->load())
            return;
        ui.post([this, guard, up, attempted, &link, ticket] {
            if (!guard->load())
                return;
            working.store(false);
            if (ticket != generation.load())
            {
                link.disconnect();
                link.restartSearch();
                state.set(sampled(false));
                return;
            }
            if (attempted && bypassedNow())
            {
                networkBypassed = true;
                observedSsid = currentSsid().value_or("");
                link.disconnect();
                link.restartSearch();
                state.set(sampled(false));
                return;
            }
            if (up && attempted)
                link.restartSearch();
            nextEndpointSample = Clock::now() + endpointInterval;
            state.set(sampled(false));
        });
    });
    return true;
}

void TunnelControl::connect()
{
    if (bypassedNow())
    {
        networkBypassed = true;
        observedSsid = currentSsid().value_or("");
        state.set(sampled(false));
        return;
    }
    if (state.get().connecting)
        return;
    run(Work::Connect);
}

void TunnelControl::disconnectTunnel()
{
    generation.fetch_add(1);
    tunnel.disconnect();
    tunnel.restartSearch();
    nextEndpointSample = Clock::now() + endpointInterval;
    state.set(sampled(false));
}

void TunnelControl::disconnect()
{
    networkPolicy.manualDisconnect();
    disconnectTunnel();
}

}
