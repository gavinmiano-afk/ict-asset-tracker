#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "asset.hpp"

namespace ict {

class AssetRegistry {
public:
    enum class Result { Ok, Duplicate, NotFound, Invalid };

    struct LoadReport {
        bool opened = false;       // false if the file does not exist yet
        std::size_t loaded = 0;    // rows accepted
        std::size_t skipped = 0;   // malformed or duplicate rows
    };

    Result add(const Asset& asset);
    Result remove(const std::string& tag);
    Result updateStatus(const std::string& tag, Status status);
    Result move(const std::string& tag, const std::string& location);

    // nullptr if the tag is unknown. The pointer is invalidated by add/remove.
    const Asset* find(const std::string& tag) const;

    // Case-insensitive substring match on tag, serial, type and location.
    std::vector<Asset> search(const std::string& term) const;

    std::vector<Asset> all() const;  // sorted by tag
    std::size_t size() const;
    std::map<Status, std::size_t> countByStatus() const;

    bool save(const std::string& path) const;
    LoadReport load(const std::string& path);

private:
    static bool validField(const std::string& s);

    std::map<std::string, Asset> byTag_;                 // ordered, so listing is sorted
    std::unordered_map<std::string, std::string> serialToTag_;  // O(1) duplicate-serial check
};

}  // namespace ict
