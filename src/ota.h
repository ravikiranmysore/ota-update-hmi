#pragma once
#include <string>

enum class State { Available, Downloading, Installing, Done, RolledBack, Rejected };

struct Vehicle {
    std::string name;
    int version = 1;
    int target = 2;
    int battery = 80;
    bool moving = false;
    bool packageVerified = true;  // simulated check, not real signing
    bool installFails = false;    // used to demonstrate rollback
    State state = State::Available;
    std::string reason;
};

constexpr int kMinBattery = 50;

// Returns why an install is not allowed. Empty means allowed.
inline std::string blockReason(const Vehicle& v) {
    if (!v.packageVerified) return "Package not verified";
    if (v.moving) return "Vehicle is moving";
    if (v.battery < kMinBattery) return "Battery below 50 %";
    return "";
}

// User approval. Only then does anything start.
inline bool approve(Vehicle& v) {
    if (v.state != State::Available && v.state != State::RolledBack) return false;
    v.reason = blockReason(v);
    if (!v.reason.empty()) return false;
    v.state = State::Downloading;
    return true;
}

inline bool reject(Vehicle& v) {
    if (v.state != State::Available) return false;
    v.state = State::Rejected;
    v.reason = "Rejected by user";
    return true;
}

// Simulates fixing the cause (charge, park, new package) or undoing a reject.
// The update still needs a new approval.
inline bool fix(Vehicle& v) {
    if (v.state == State::Downloading || v.state == State::Installing ||
        v.state == State::Done || v.reason.empty()) return false;
    v.battery = 80;
    v.moving = false;
    v.packageVerified = true;
    v.installFails = false;
    v.state = State::Available;
    v.reason.clear();
    return true;
}

// Moves a running update one step forward.
inline void advance(Vehicle& v) {
    if (v.state == State::Downloading) {
        v.reason = blockReason(v);  // check again before install
        v.state = v.reason.empty() ? State::Installing : State::Available;
    } else if (v.state == State::Installing) {
        if (v.installFails) {
            v.state = State::RolledBack;  // old version stays
            v.reason = "Install failed, old version kept";
        } else {
            v.version = v.target;
            v.state = State::Done;
        }
    }
}
