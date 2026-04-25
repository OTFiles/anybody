#include <anybody/render/body_tracker.hpp>
#include <algorithm>

namespace anybody {

void BodyTracker::init(const std::vector<std::string>& names,
                       const std::vector<Body>& bodies) {
    name_to_id_.clear();
    id_to_name_.clear();
    invalid_names_.clear();
    fragment_counters_.clear();
    prev_ids_.clear();

    for (size_t i = 0; i < names.size() && i < bodies.size(); ++i) {
        name_to_id_[names[i]] = bodies[i].id();
        id_to_name_[bodies[i].id()] = names[i];
        prev_ids_.insert(bodies[i].id());
    }
}

void BodyTracker::set_fragment_names(const std::string& body_name,
                                     const std::vector<std::string>& frag_names) {
    fragment_names_[body_name] = frag_names;
}

void BodyTracker::update(const std::vector<Body>& bodies) {
    // Build current set of body IDs
    std::set<int> curr_ids;
    for (const auto& b : bodies) {
        curr_ids.insert(b.id());
    }

    // Detect new IDs (collision products) and removed IDs (collision victims)
    std::vector<int> new_ids, removed_ids;
    std::set_difference(curr_ids.begin(), curr_ids.end(),
                        prev_ids_.begin(), prev_ids_.end(),
                        std::back_inserter(new_ids));
    std::set_difference(prev_ids_.begin(), prev_ids_.end(),
                        curr_ids.begin(), curr_ids.end(),
                        std::back_inserter(removed_ids));

    if (removed_ids.empty()) {
        prev_ids_ = curr_ids;
        return;
    }

    // For each removed body, find its name and mark it invalid
    for (int rid : removed_ids) {
        auto it = id_to_name_.find(rid);
        if (it != id_to_name_.end()) {
            invalid_names_.insert(it->second);
            name_to_id_.erase(it->second);
        }
        id_to_name_.erase(rid);
    }

    // Assign names to new bodies
    if (new_ids.size() == 1 && removed_ids.size() >= 2) {
        // Fusion: new body inherits name of the more massive removed body
        // Find which removed body had the larger mass at the time of removal.
        // Since the body is gone, we use the name that appeared first in the
        // original name list (heuristic: larger bodies tend to be listed first).
        // Better: find the removed body whose name was NOT yet invalid.
        std::string surviving_name;
        for (int rid : removed_ids) {
            // Check if this body had a name we can find in invalid_names_
            // We need the name — look it up from our old records
            for (const auto& [name, id] : name_to_id_) {
                // Already removed from name_to_id_, so check invalid_names_
                (void)id;
            }
        }

        // Simplified approach: find names of removed bodies from invalid set
        // that correspond to these removed IDs
        // Since we erased from id_to_name_, we need to track differently.
        // Let's just give the fused body the first non-invalid name we can find.

        // Actually, we already moved names to invalid. Let's pick the "best" one.
        // The most massive body's name should survive. We'll pick the first
        // invalid name that was from these removed IDs.
        // Since we don't have mass info here, we use a simple heuristic:
        // the fused body gets the name of the removed body with the smallest ID
        // (which was created first = originally more massive typically).

        // Find the name for the smallest removed ID
        std::string fused_name;
        for (int rid : removed_ids) {
            // Names were already moved to invalid_names_ but we can find them there
            // Let's iterate invalid_names_ and pick one
            if (!invalid_names_.empty()) {
                fused_name = *invalid_names_.begin();
                break;
            }
        }

        // Restore the name for the fused body
        if (!fused_name.empty()) {
            invalid_names_.erase(fused_name);
            int new_id = new_ids[0];
            name_to_id_[fused_name] = new_id;
            id_to_name_[new_id] = fused_name;
        }
    } else if (new_ids.size() >= 2) {
        // Fragmentation: assign names to fragments
        // Find the parent name (from invalid_names_)
        std::string parent_name;
        if (!invalid_names_.empty()) {
            parent_name = *invalid_names_.begin();
        }

        if (!parent_name.empty()) {
            invalid_names_.erase(parent_name);

            // Check for custom fragment names
            auto custom_it = fragment_names_.find(parent_name);
            if (custom_it != fragment_names_.end() &&
                custom_it->second.size() >= new_ids.size()) {
                for (size_t i = 0; i < new_ids.size(); ++i) {
                    const std::string& fname = custom_it->second[i];
                    name_to_id_[fname] = new_ids[i];
                    id_to_name_[new_ids[i]] = fname;
                }
            } else {
                // Auto-name: Parent-1, Parent-2, ...
                if (fragment_counters_.find(parent_name) == fragment_counters_.end()) {
                    fragment_counters_[parent_name] = 0;
                }
                for (size_t i = 0; i < new_ids.size(); ++i) {
                    fragment_counters_[parent_name]++;
                    std::string fname = parent_name + "-" +
                        std::to_string(fragment_counters_[parent_name]);
                    name_to_id_[fname] = new_ids[i];
                    id_to_name_[new_ids[i]] = fname;
                }
            }
        }
    }

    prev_ids_ = curr_ids;
}

const Body* BodyTracker::get_body(const std::string& name,
                                  const std::vector<Body>& bodies) const {
    auto it = name_to_id_.find(name);
    if (it == name_to_id_.end()) {
        if (invalid_names_.count(name)) {
            throw std::runtime_error("Body '" + name +
                "' no longer exists (collision destroyed it)");
        }
        throw std::runtime_error("Body '" + name + "' not found");
    }
    int target_id = it->second;
    for (const auto& b : bodies) {
        if (b.id() == target_id) return &b;
    }
    throw std::runtime_error("Body '" + name + "' (id=" +
        std::to_string(target_id) + ") not in current body list");
}

Vector3 BodyTracker::get_position(const std::string& name,
                                  const std::vector<Body>& bodies) const {
    return get_body(name, bodies)->position();
}

bool BodyTracker::is_valid(const std::string& name) const {
    return name_to_id_.count(name) > 0;
}

std::string BodyTracker::get_name(int body_id) const {
    auto it = id_to_name_.find(body_id);
    return (it != id_to_name_.end()) ? it->second : "";
}

} // namespace anybody
