#ifndef AKIRA_TUNNEL_RECOVERY_HPP
#define AKIRA_TUNNEL_RECOVERY_HPP

#include <string>
#include <utility>

namespace akira::network {

// Platform-independent connection recovery decisions. An empty fingerprint
// means that the IPv4 network is not ready yet.
class TunnelRecovery {
public:
    enum class Action { None, Reconnect };

    Action observeNetwork(const std::string& current, bool wanted)
    {
        if (!wanted)
        {
            previous = current;
            initialized = true;
            reconnectPending = false;
            return Action::None;
        }
        if (current.empty())
        {
            reconnectPending = reconnectPending || initialized;
            return Action::None;
        }
        if (!initialized)
        {
            previous = current;
            initialized = true;
            reconnectPending = false;
            return Action::None;
        }

        const bool changed = previous != current;
        previous = current;
        const bool reconnect = reconnectPending || changed;
        reconnectPending = false;
        return reconnect ? Action::Reconnect : Action::None;
    }

    Action observeFocus(bool focused, bool wanted)
    {
        if (!focused)
        {
            resumePending = resumePending || wanted;
            return Action::None;
        }
        if (!wanted)
        {
            resumePending = false;
            return Action::None;
        }
        return std::exchange(resumePending, false) ? Action::Reconnect : Action::None;
    }

private:
    std::string previous;
    bool initialized = false;
    bool reconnectPending = false;
    bool resumePending = false;
};

} // namespace akira::network

#endif // AKIRA_TUNNEL_RECOVERY_HPP
