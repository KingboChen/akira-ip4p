#include "test_util.hpp"

#include "network/wireguard_network_policy.hpp"

#include <optional>
#include <string>
#include <utility>

using akira::network::WireGuardNetworkPolicy;
using Policy = WireGuardNetworkPolicy;
using Observation = WireGuardNetworkPolicy::Observation;

static Observation observation(std::optional<std::string> ssid, std::string bypass = "Bypass", bool ready = true,
    bool active = false)
{
    return Observation{
        .ssid = std::move(ssid),
        .bypassSsid = std::move(bypass),
        .networkReady = ready,
        .configured = true,
        .tunnelActive = active,
    };
}

TEST(wireguard_policy_preserves_manual_mode_when_no_bypass_is_configured)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi", "")) == Policy::Action::None);
    CHECK(policy.observe(observation("Other", "")) == Policy::Action::None);
}

TEST(wireguard_policy_connects_on_startup_on_an_allowed_ssid)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::Connect);
    CHECK(policy.observe(observation("WiFi", "Bypass", true, true)) == Policy::Action::None);
}

TEST(wireguard_policy_waits_for_network_readiness_and_checks_the_ssid)
{
    Policy policy;
    CHECK(policy.observe(observation(std::nullopt, "Bypass", false)) == Policy::Action::None);
    CHECK(policy.automaticPending);
    CHECK(policy.observe(observation("Bypass", "Bypass", true)) == Policy::Action::None);
    CHECK(policy.observe(observation("WiFi", "Bypass", true)) == Policy::Action::Connect);
}

TEST(wireguard_policy_disconnects_and_stays_disconnected_on_the_bypass_ssid)
{
    Policy policy;
    CHECK(policy.observe(observation("Bypass", "Bypass", true, true)) == Policy::Action::Disconnect);
    CHECK(policy.observe(observation("Bypass")) == Policy::Action::None);
    CHECK(policy.observe(observation("Bypass")) == Policy::Action::None);
}

TEST(wireguard_policy_connects_after_leaving_the_bypass_ssid)
{
    Policy policy;
    CHECK(policy.observe(observation("Bypass")) == Policy::Action::None);
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::Connect);
}

TEST(wireguard_policy_connects_after_switching_between_allowed_ssids)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi-A")) == Policy::Action::Connect);
    CHECK(policy.observe(observation("WiFi-B")) == Policy::Action::Connect);
}

TEST(wireguard_policy_manual_disconnect_is_sticky_until_the_ssid_changes)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi-A")) == Policy::Action::Connect);
    policy.manualDisconnect();
    CHECK(policy.observe(observation("WiFi-A")) == Policy::Action::None);
    CHECK(policy.observe(observation("WiFi-A")) == Policy::Action::None);
    CHECK(policy.observe(observation("WiFi-B")) == Policy::Action::Connect);
}

TEST(wireguard_policy_does_not_retry_a_failed_connection_on_the_same_ssid)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::Connect);
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::None);
}

TEST(wireguard_policy_changing_the_setting_restores_an_allowed_connection)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::Connect);
    policy.manualDisconnect();
    CHECK(policy.observe(observation("WiFi", "OtherBypass")) == Policy::Action::Connect);
    policy.manualDisconnect();
    CHECK(policy.observe(observation("WiFi", "")) == Policy::Action::Connect);
    CHECK(policy.observe(observation("WiFi", "")) == Policy::Action::None);
}

TEST(wireguard_policy_manual_disconnect_during_network_loss_is_not_overridden)
{
    Policy policy;
    CHECK(policy.observe(observation("WiFi-A")) == Policy::Action::Connect);
    CHECK(policy.observe(observation(std::nullopt, "Bypass", false)) == Policy::Action::None);
    policy.manualDisconnect();
    CHECK(policy.observe(observation("WiFi-A")) == Policy::Action::None);
    CHECK(policy.observe(observation("WiFi-B")) == Policy::Action::Connect);
}

TEST(wireguard_policy_defers_a_connect_while_another_worker_is_active)
{
    Policy policy;
    CHECK(policy.observe(observation("Bypass")) == Policy::Action::None);
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::Connect);
    policy.deferConnect();
    CHECK(policy.automaticPending);
    CHECK(policy.observe(observation("WiFi")) == Policy::Action::Connect);
}

TEST(wireguard_policy_matches_ssids_exactly_and_case_sensitively)
{
    Policy policy;
    CHECK(policy.observe(observation("Home", "home", true, true)) == Policy::Action::None);
    CHECK(policy.observe(observation("home", "home", true, true)) == Policy::Action::Disconnect);
}
