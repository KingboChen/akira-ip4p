#ifndef AKIRA_WIREGUARD_NETWORK_POLICY_HPP
#define AKIRA_WIREGUARD_NETWORK_POLICY_HPP

#include <optional>
#include <string>
#include <utility>

namespace akira::network {

// Decides when an SSID bypass policy should connect or disconnect WireGuard.
// SSIDs are compared as exact, case-sensitive byte strings. An empty bypass
// setting disables automatic connections until the setting is changed again.
class WireGuardNetworkPolicy {
public:
    struct Observation {
        std::optional<std::string> ssid;
        std::string bypassSsid;
        bool networkReady = false;
        bool configured = false;
        bool tunnelActive = false;
    };

    enum class Action { None, Connect, Disconnect };

    Action observe(const Observation& observed)
    {
        const bool first = !initialized;
        initialized = true;
        const bool known = observed.ssid.has_value();
        const bool enabled = !observed.bypassSsid.empty();
        const bool wasEnabled = !previousBypassSsid.empty();
        const bool bypassed = known && enabled && *observed.ssid == observed.bypassSsid;
        const bool ssidChanged = known && previousSsid && *observed.ssid != *previousSsid;
        const bool settingChanged = !first && observed.bypassSsid != previousBypassSsid;
        const bool leftBypass = known && previousBypassed && !bypassed;

        Action action = Action::None;
        if (bypassed)
        {
            automaticPending = false;
            manuallySuppressed = false;
            suppressedSsid.reset();
            if (observed.tunnelActive)
                action = Action::Disconnect;
        }
        else if (first)
        {
            automaticPending = enabled && observed.configured && !observed.tunnelActive;
        }
        else if (ssidChanged || leftBypass || (settingChanged && (enabled || wasEnabled)))
        {
            manuallySuppressed = false;
            suppressedSsid.reset();
            automaticPending = (enabled || wasEnabled) && observed.configured && !observed.tunnelActive;
        }

        if (manuallySuppressed)
        {
            if (known && !suppressedSsid)
                suppressedSsid = *observed.ssid;
            automaticPending = false;
        }
        if (observed.tunnelActive)
            automaticPending = false;

        if (action == Action::None && automaticPending && observed.networkReady && known && observed.configured
            && !observed.tunnelActive)
        {
            action = Action::Connect;
            automaticPending = false;
        }

        if (known)
        {
            previousSsid = *observed.ssid;
            previousBypassed = bypassed;
        }
        previousBypassSsid = observed.bypassSsid;
        return action;
    }

    void manualDisconnect()
    {
        automaticPending = false;
        manuallySuppressed = true;
        suppressedSsid = previousSsid;
    }

    void deferConnect()
    {
        if (!manuallySuppressed)
            automaticPending = true;
    }

    bool automaticPending = false;

private:
    bool initialized = false;
    bool previousBypassed = false;
    bool manuallySuppressed = false;
    std::optional<std::string> previousSsid;
    std::optional<std::string> suppressedSsid;
    std::string previousBypassSsid;
};

} // namespace akira::network

#endif // AKIRA_WIREGUARD_NETWORK_POLICY_HPP
