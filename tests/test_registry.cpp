// Minimal dependency-free tests. Build and run with `make test`.
#include <cstdio>
#include <iostream>
#include <string>

#include "registry.hpp"

using ict::Asset;
using ict::AssetRegistry;
using ict::Status;
using Result = AssetRegistry::Result;

static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static Asset make(const std::string& tag, const std::string& serial,
                  const std::string& type = "desktop", const std::string& loc = "Lab 1") {
    Asset a;
    a.tag = tag;
    a.serial = serial;
    a.type = type;
    a.location = loc;
    return a;
}

static void testAddAndFind() {
    AssetRegistry r;
    CHECK(r.add(make("T-1", "SN-1")) == Result::Ok);
    CHECK(r.size() == 1);
    const Asset* a = r.find("T-1");
    CHECK(a != nullptr);
    CHECK(a && a->serial == "SN-1");
    CHECK(a && a->status == Status::InStore);
    CHECK(r.find("missing") == nullptr);
}

static void testRejectsDuplicatesAndInvalid() {
    AssetRegistry r;
    CHECK(r.add(make("T-1", "SN-1")) == Result::Ok);
    CHECK(r.add(make("T-1", "SN-2")) == Result::Duplicate);  // same tag
    CHECK(r.add(make("T-2", "SN-1")) == Result::Duplicate);  // same serial
    CHECK(r.add(make("", "SN-3")) == Result::Invalid);       // empty tag
    CHECK(r.add(make("T-3", "SN,3")) == Result::Invalid);    // comma breaks CSV
    CHECK(r.size() == 1);
}

static void testUpdateMoveRemove() {
    AssetRegistry r;
    r.add(make("T-1", "SN-1"));
    CHECK(r.updateStatus("T-1", Status::UnderRepair) == Result::Ok);
    CHECK(r.find("T-1")->status == Status::UnderRepair);
    CHECK(r.updateStatus("nope", Status::InUse) == Result::NotFound);

    CHECK(r.move("T-1", "Lab 7") == Result::Ok);
    CHECK(r.find("T-1")->location == "Lab 7");
    CHECK(r.move("T-1", "") == Result::Invalid);

    CHECK(r.remove("T-1") == Result::Ok);
    CHECK(r.remove("T-1") == Result::NotFound);
    // A removed asset's serial can be registered again.
    CHECK(r.add(make("T-9", "SN-1")) == Result::Ok);
}

static void testSearchIsCaseInsensitive() {
    AssetRegistry r;
    r.add(make("T-1", "SN-1", "projector", "Hall A"));
    r.add(make("T-2", "SN-2", "desktop", "Lab 3"));
    CHECK(r.search("PROJ").size() == 1);
    CHECK(r.search("lab").size() == 1);
    CHECK(r.search("sn-").size() == 2);
    CHECK(r.search("zzz").empty());
}

static void testReport() {
    AssetRegistry r;
    r.add(make("T-1", "SN-1"));
    r.add(make("T-2", "SN-2"));
    r.updateStatus("T-1", Status::InUse);
    auto counts = r.countByStatus();
    CHECK(counts[Status::InUse] == 1);
    CHECK(counts[Status::InStore] == 1);
    CHECK(counts.count(Status::Retired) == 0);
}

static void testSaveAndLoadRoundTrip() {
    const std::string path = "test_roundtrip.csv";
    {
        AssetRegistry r;
        r.add(make("T-2", "SN-2", "switch", "Server Room"));
        r.add(make("T-1", "SN-1"));
        r.updateStatus("T-2", Status::Retired);
        CHECK(r.save(path));
    }
    AssetRegistry loaded;
    auto report = loaded.load(path);
    CHECK(report.opened);
    CHECK(report.loaded == 2);
    CHECK(report.skipped == 0);
    CHECK(loaded.find("T-2") != nullptr);
    CHECK(loaded.find("T-2")->location == "Server Room");
    CHECK(loaded.find("T-2")->status == Status::Retired);
    CHECK(loaded.all().front().tag == "T-1");  // listing is sorted by tag
    std::remove(path.c_str());
}

static void testLoadSkipsBadRows() {
    const std::string path = "test_badrows.csv";
    {
        std::FILE* f = std::fopen(path.c_str(), "w");
        std::fputs("tag,serial,type,location,status\n"
                   "T-1,SN-1,desktop,Lab 1,in-use\n"
                   "T-2,SN-2,desktop,Lab 1,flying\n"   // bad status
                   "T-3,SN-3,desktop\n"                  // too few fields
                   "T-1,SN-9,desktop,Lab 1,in-use\n",    // duplicate tag
                   f);
        std::fclose(f);
    }
    AssetRegistry r;
    auto report = r.load(path);
    CHECK(report.loaded == 1);
    CHECK(report.skipped == 3);
    std::remove(path.c_str());

    AssetRegistry fresh;
    CHECK(!fresh.load("does_not_exist.csv").opened);
}

static void testStatusParsing() {
    Status s = Status::InStore;
    CHECK(ict::parseStatus("under-repair", s));
    CHECK(s == Status::UnderRepair);
    CHECK(!ict::parseStatus("broken", s));
    CHECK(s == Status::UnderRepair);  // untouched on failure
    CHECK(ict::toString(Status::InUse) == "in-use");
}

int main() {
    testAddAndFind();
    testRejectsDuplicatesAndInvalid();
    testUpdateMoveRemove();
    testSearchIsCaseInsensitive();
    testReport();
    testSaveAndLoadRoundTrip();
    testLoadSkipsBadRows();
    testStatusParsing();

    if (failures == 0) {
        std::cout << "All tests passed.\n";
        return 0;
    }
    std::cerr << failures << " check(s) failed.\n";
    return 1;
}
