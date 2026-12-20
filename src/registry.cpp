#include "registry.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace ict {

namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    std::stringstream ss(line);
    while (std::getline(ss, field, ',')) fields.push_back(field);
    if (!line.empty() && line.back() == ',') fields.emplace_back();
    return fields;
}

}  // namespace

bool AssetRegistry::validField(const std::string& s) {
    // Fields are stored in a simple CSV, so commas and newlines are not allowed.
    return !s.empty() && s.find_first_of(",\r\n") == std::string::npos;
}

AssetRegistry::Result AssetRegistry::add(const Asset& asset) {
    if (!validField(asset.tag) || !validField(asset.serial) ||
        !validField(asset.type) || !validField(asset.location)) {
        return Result::Invalid;
    }
    if (byTag_.count(asset.tag) || serialToTag_.count(asset.serial)) {
        return Result::Duplicate;
    }
    byTag_.emplace(asset.tag, asset);
    serialToTag_.emplace(asset.serial, asset.tag);
    return Result::Ok;
}

AssetRegistry::Result AssetRegistry::remove(const std::string& tag) {
    auto it = byTag_.find(tag);
    if (it == byTag_.end()) return Result::NotFound;
    serialToTag_.erase(it->second.serial);
    byTag_.erase(it);
    return Result::Ok;
}

AssetRegistry::Result AssetRegistry::updateStatus(const std::string& tag, Status status) {
    auto it = byTag_.find(tag);
    if (it == byTag_.end()) return Result::NotFound;
    it->second.status = status;
    return Result::Ok;
}

AssetRegistry::Result AssetRegistry::move(const std::string& tag, const std::string& location) {
    if (!validField(location)) return Result::Invalid;
    auto it = byTag_.find(tag);
    if (it == byTag_.end()) return Result::NotFound;
    it->second.location = location;
    return Result::Ok;
}

const Asset* AssetRegistry::find(const std::string& tag) const {
    auto it = byTag_.find(tag);
    return it == byTag_.end() ? nullptr : &it->second;
}

std::vector<Asset> AssetRegistry::search(const std::string& term) const {
    const std::string needle = lower(term);
    std::vector<Asset> hits;
    for (const auto& entry : byTag_) {
        const Asset& a = entry.second;
        if (lower(a.tag).find(needle) != std::string::npos ||
            lower(a.serial).find(needle) != std::string::npos ||
            lower(a.type).find(needle) != std::string::npos ||
            lower(a.location).find(needle) != std::string::npos) {
            hits.push_back(a);
        }
    }
    return hits;
}

std::vector<Asset> AssetRegistry::all() const {
    std::vector<Asset> out;
    out.reserve(byTag_.size());
    for (const auto& entry : byTag_) out.push_back(entry.second);
    return out;
}

std::size_t AssetRegistry::size() const { return byTag_.size(); }

std::map<Status, std::size_t> AssetRegistry::countByStatus() const {
    std::map<Status, std::size_t> counts;
    for (const auto& entry : byTag_) ++counts[entry.second.status];
    return counts;
}

bool AssetRegistry::save(const std::string& path) const {
    std::ofstream out(path, std::ios::trunc);
    if (!out) return false;
    out << "tag,serial,type,location,status\n";
    for (const auto& entry : byTag_) {
        const Asset& a = entry.second;
        out << a.tag << ',' << a.serial << ',' << a.type << ',' << a.location << ','
            << toString(a.status) << '\n';
    }
    return static_cast<bool>(out);
}

AssetRegistry::LoadReport AssetRegistry::load(const std::string& path) {
    LoadReport report;
    std::ifstream in(path);
    if (!in) return report;
    report.opened = true;

    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (first) {  // header row
            first = false;
            continue;
        }
        if (line.empty()) continue;

        auto f = splitCsv(line);
        Asset a;
        if (f.size() != 5 || !parseStatus(f[4], a.status)) {
            ++report.skipped;
            continue;
        }
        a.tag = f[0];
        a.serial = f[1];
        a.type = f[2];
        a.location = f[3];
        if (add(a) == Result::Ok) ++report.loaded;
        else ++report.skipped;
    }
    return report;
}

}  // namespace ict
