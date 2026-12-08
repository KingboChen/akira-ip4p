#include "test_util.hpp"

#include "network/tunnel_recovery.hpp"

using akira::network::TunnelRecovery;

TEST(tunnel_recovery_ignores_a_stable_network)
{
    TunnelRecovery recovery;
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::None);
}

TEST(tunnel_recovery_reconnects_after_network_loss_even_with_the_same_address)
{
    TunnelRecovery recovery;
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("", true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::Reconnect);
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::None);
}

TEST(tunnel_recovery_reconnects_when_the_network_fingerprint_changes)
{
    TunnelRecovery recovery;
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("wifi-b", true) == TunnelRecovery::Action::Reconnect);
}

TEST(tunnel_recovery_does_not_override_a_manual_disconnect)
{
    TunnelRecovery recovery;
    CHECK(recovery.observeNetwork("wifi-a", true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("", true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("wifi-b", false) == TunnelRecovery::Action::None);
    CHECK(recovery.observeNetwork("wifi-b", false) == TunnelRecovery::Action::None);
}

TEST(tunnel_recovery_reconnects_after_lock_screen_resume)
{
    TunnelRecovery recovery;
    CHECK(recovery.observeFocus(true, true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeFocus(false, true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeFocus(true, true) == TunnelRecovery::Action::Reconnect);
    CHECK(recovery.observeFocus(true, true) == TunnelRecovery::Action::None);
}

TEST(tunnel_recovery_discards_resume_when_the_user_disconnected)
{
    TunnelRecovery recovery;
    CHECK(recovery.observeFocus(false, true) == TunnelRecovery::Action::None);
    CHECK(recovery.observeFocus(true, false) == TunnelRecovery::Action::None);
    CHECK(recovery.observeFocus(true, true) == TunnelRecovery::Action::None);
}
