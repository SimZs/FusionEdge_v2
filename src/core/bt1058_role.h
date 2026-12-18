#pragma once

#include <cstdint>
#include <string_view>

enum btModuleRole_e : uint8_t {
    BT_ROLE_UNKNOWN = 0,
    BT_ROLE_SINK,
    BT_ROLE_SOURCE,
};

// Only trust replies in their own query window. Boot announcements also
// include +PROFILE and +DEVMOD, before the module accepts commands.
class Bt1058RoleProbe {
    using Role = btModuleRole_e;
    enum class Query { None, Modcfg, Profile };
    Query pending_ = Query::None;
    bool profile_ = false;
    Role role_ = BT_ROLE_UNKNOWN;

public:
    constexpr void begin(std::string_view command) {
        pending_ = Query::None;
        if (command == "AT+MODCFG") {
            profile_ = false;
            role_ = BT_ROLE_UNKNOWN;
            pending_ = Query::Modcfg;
        } else if (command == "AT+PROFILE" && profile_) {
            pending_ = Query::Profile;
        }
    }

    constexpr void receive(std::string_view line) {
        if (pending_ == Query::None) return;
        if (pending_ == Query::Modcfg && line == "ERROR") {
            profile_ = true;
        } else if (pending_ == Query::Modcfg && line.substr(0, 8) == "+MODCFG=") {
            if (line == "+MODCFG=0") role_ = BT_ROLE_SINK;
            if (line == "+MODCFG=1") role_ = BT_ROLE_SOURCE;
        } else if (pending_ == Query::Profile && line.substr(0, 9) == "+PROFILE=") {
            if (line == "+PROFILE=171") role_ = BT_ROLE_SINK;
            if (line == "+PROFILE=339") role_ = BT_ROLE_SOURCE;
        } else if (line != "OK" && line != "ERROR") {
            return; // unrelated asynchronous notification
        }
        pending_ = Query::None;
    }

    constexpr Role role() const { return role_; }
    constexpr const char* key() const { return profile_ ? "PROFILE" : "MODCFG"; }
    constexpr unsigned value(Role desired) const {
        if (profile_) return desired == BT_ROLE_SOURCE ? 339U : 171U;
        return desired == BT_ROLE_SOURCE ? 1U : 0U;
    }
};
