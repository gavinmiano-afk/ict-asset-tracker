#pragma once

#include <string>

namespace ict {

enum class Status { InUse, InStore, UnderRepair, Retired };

struct Asset {
    std::string tag;       // asset tag stuck on the device, e.g. KCA-0001
    std::string serial;    // manufacturer serial number
    std::string type;      // e.g. desktop, projector, switch
    std::string location;  // e.g. "Lab 3"
    Status status = Status::InStore;
};

// "in-use", "in-store", "under-repair", "retired"
std::string toString(Status s);

// Returns false (and leaves `out` untouched) if the text is not a known status.
bool parseStatus(const std::string& text, Status& out);

}  // namespace ict
