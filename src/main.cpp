#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "registry.hpp"

using ict::Asset;
using ict::AssetRegistry;
using ict::Status;

namespace {

void usage() {
    std::cout <<
        "ICT Asset Tracker - keep track of lab and lecture hall equipment\n\n"
        "Usage: tracker [--db FILE] <command> [arguments]\n\n"
        "Commands:\n"
        "  add <tag> <serial> <type> <location>   register a new asset (starts as in-store)\n"
        "  list                                   list all assets\n"
        "  find <text>                            search tag, serial, type or location\n"
        "  status <tag> <status>                  in-use | in-store | under-repair | retired\n"
        "  move <tag> <location>                  record a new location\n"
        "  remove <tag>                           delete an asset\n"
        "  report                                 totals by status\n"
        "  help                                   show this message\n\n"
        "Quote values that contain spaces, e.g. \"Lab 3\". Default database: assets.csv\n";
}

void printTable(const std::vector<Asset>& assets) {
    if (assets.empty()) {
        std::cout << "No assets found.\n";
        return;
    }
    std::cout << std::left << std::setw(12) << "TAG" << std::setw(16) << "SERIAL"
              << std::setw(12) << "TYPE" << std::setw(16) << "LOCATION" << "STATUS\n";
    for (const Asset& a : assets) {
        std::cout << std::left << std::setw(12) << a.tag << std::setw(16) << a.serial
                  << std::setw(12) << a.type << std::setw(16) << a.location
                  << ict::toString(a.status) << '\n';
    }
}

// Prints a message for a non-Ok result and returns the process exit code.
int finish(AssetRegistry::Result r, const std::string& okMessage) {
    switch (r) {
        case AssetRegistry::Result::Ok:
            std::cout << okMessage << '\n';
            return 0;
        case AssetRegistry::Result::Duplicate:
            std::cerr << "Error: that tag or serial number is already registered.\n";
            return 1;
        case AssetRegistry::Result::NotFound:
            std::cerr << "Error: no asset with that tag.\n";
            return 1;
        case AssetRegistry::Result::Invalid:
            std::cerr << "Error: values must be non-empty and must not contain commas.\n";
            return 1;
    }
    return 1;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);

    std::string dbPath = "assets.csv";
    if (args.size() >= 2 && args[0] == "--db") {
        dbPath = args[1];
        args.erase(args.begin(), args.begin() + 2);
    }

    if (args.empty()) {
        usage();
        return 2;
    }
    const std::string cmd = args[0];
    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        usage();
        return 0;
    }

    AssetRegistry registry;
    const auto report = registry.load(dbPath);
    if (report.skipped > 0) {
        std::cerr << "Warning: skipped " << report.skipped << " malformed or duplicate row(s) in "
                  << dbPath << ".\n";
    }

    auto needArgs = [&](std::size_t n) {
        if (args.size() != n + 1) {
            std::cerr << "Error: '" << cmd << "' expects " << n << " argument(s). Try 'help'.\n";
            return false;
        }
        return true;
    };

    // Commands that change data save the database only when they succeed.
    auto saveAfter = [&](int code) {
        if (code != 0) return code;
        if (!registry.save(dbPath)) {
            std::cerr << "Error: could not write " << dbPath << ".\n";
            return 1;
        }
        return 0;
    };

    if (cmd == "add") {
        if (!needArgs(4)) return 2;
        Asset a;
        a.tag = args[1];
        a.serial = args[2];
        a.type = args[3];
        a.location = args[4];
        return saveAfter(finish(registry.add(a), "Added " + a.tag + "."));
    }
    if (cmd == "list") {
        if (!needArgs(0)) return 2;
        printTable(registry.all());
        return 0;
    }
    if (cmd == "find") {
        if (!needArgs(1)) return 2;
        printTable(registry.search(args[1]));
        return 0;
    }
    if (cmd == "status") {
        if (!needArgs(2)) return 2;
        Status s;
        if (!ict::parseStatus(args[2], s)) {
            std::cerr << "Error: status must be in-use, in-store, under-repair or retired.\n";
            return 2;
        }
        return saveAfter(finish(registry.updateStatus(args[1], s),
                                args[1] + " is now " + args[2] + "."));
    }
    if (cmd == "move") {
        if (!needArgs(2)) return 2;
        return saveAfter(finish(registry.move(args[1], args[2]),
                                args[1] + " moved to " + args[2] + "."));
    }
    if (cmd == "remove") {
        if (!needArgs(1)) return 2;
        return saveAfter(finish(registry.remove(args[1]), "Removed " + args[1] + "."));
    }
    if (cmd == "report") {
        if (!needArgs(0)) return 2;
        const auto counts = registry.countByStatus();
        std::cout << "Total assets: " << registry.size() << '\n';
        for (Status s : {Status::InUse, Status::InStore, Status::UnderRepair, Status::Retired}) {
            auto it = counts.find(s);
            std::cout << "  " << std::left << std::setw(14) << ict::toString(s)
                      << (it == counts.end() ? 0 : it->second) << '\n';
        }
        return 0;
    }

    std::cerr << "Error: unknown command '" << cmd << "'. Try 'help'.\n";
    return 2;
}
