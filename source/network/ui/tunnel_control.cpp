#include "network/ui/tunnel_control.hpp"

#include <format>

#include "app/ui_dispatcher.hpp"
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
        .address = up ? tunnel.address() : std::string(),
        .error = up ? std::string() : tunnel.lastError(),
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

void TunnelControl::refresh()
{
    state.set(sampled(state.get().connecting));
}

void TunnelControl::focusChanged(bool focused)
{
    const Status status = state.get();
    if (recovery.observeFocus(focused, status.connected || status.connecting) == TunnelRecovery::Action::Reconnect)
        run(Work::Reconnect);
}

void TunnelControl::tick()
{
    const auto now = Clock::now();
    if (now >= nextNetworkSample)
    {
        nextNetworkSample = now + networkInterval;
        refresh();
        const Status status = state.get();
        const bool wanted = status.connected || status.connecting;
        if (recovery.observeNetwork(networkFingerprint(), wanted) == TunnelRecovery::Action::Reconnect)
            run(Work::Reconnect);
    }

    if (now >= nextEndpointSample && state.get().connected && !working.load())
    {
        nextEndpointSample = now + endpointInterval;
        run(Work::CheckEndpoint);
    }
}

void TunnelControl::run(Work work)
{
    if (working.exchange(true))
        return;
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
            if (up && attempted)
                link.restartSearch();
            nextEndpointSample = Clock::now() + endpointInterval;
            state.set(sampled(false));
        });
    });
}

void TunnelControl::connect()
{
    if (state.get().connecting)
        return;
    run(Work::Connect);
}

void TunnelControl::disconnect()
{
    generation.fetch_add(1);
    tunnel.disconnect();
    tunnel.restartSearch();
    nextEndpointSample = Clock::now() + endpointInterval;
    state.set(sampled(false));
}

}
