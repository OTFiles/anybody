#pragma once

#include <anybody/body.hpp>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <stdexcept>

namespace anybody {

/// Tracks body names across collisions (fusion/fragmentation).
///
/// Naming rules:
/// - Fusion: merged body inherits the name of the more massive participant.
/// - Fragmentation: original name becomes invalid; fragments named "Name-1", "Name-2".
///   If custom fragment names are provided, those are used instead.
/// - Querying an invalid name throws std::runtime_error.
class BodyTracker {
public:
    /// Initialize with body names. names[i] corresponds to bodies[i].
    void init(const std::vector<std::string>& names, const std::vector<Body>& bodies);

    /// Set custom fragment names for a given body name.
    /// e.g. fragment_names_["Alpha"] = {"Alpha-a", "Alpha-b"}
    void set_fragment_names(const std::string& body_name,
                            const std::vector<std::string>& frag_names);

    /// Update tracking after a simulation step.
    /// Compares old body IDs with current bodies to detect collisions.
    void update(const std::vector<Body>& bodies);

    /// Get body by name. Throws if name is invalid.
    const Body* get_body(const std::string& name, const std::vector<Body>& bodies) const;

    /// Get body position by name. Throws if name is invalid.
    Vector3 get_position(const std::string& name, const std::vector<Body>& bodies) const;

    /// Check if a name is currently valid
    bool is_valid(const std::string& name) const;

    /// Get name for a body id (reverse lookup). Returns "" if not found.
    std::string get_name(int body_id) const;

private:
    /// name → body_id mapping (only valid names)
    std::map<std::string, int> name_to_id_;

    /// body_id → name mapping
    std::map<int, std::string> id_to_name_;

    /// Set of invalid (post-collision) names
    std::set<std::string> invalid_names_;

    /// Custom fragment names: parent_name → list of fragment names
    std::map<std::string, std::vector<std::string>> fragment_names_;

    /// Counter for auto-naming fragments per parent
    std::map<std::string, int> fragment_counters_;

    /// Previous set of body IDs (for change detection)
    std::set<int> prev_ids_;
};

} // namespace anybody
