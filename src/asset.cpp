#include "asset.hpp"

namespace ict {

std::string toString(Status s) {
    switch (s) {
        case Status::InUse:       return "in-use";
        case Status::InStore:     return "in-store";
        case Status::UnderRepair: return "under-repair";
        case Status::Retired:     return "retired";
    }
    return "unknown";
}

bool parseStatus(const std::string& text, Status& out) {
    if (text == "in-use")             out = Status::InUse;
    else if (text == "in-store")      out = Status::InStore;
    else if (text == "under-repair")  out = Status::UnderRepair;
    else if (text == "retired")       out = Status::Retired;
    else return false;
    return true;
}

}  // namespace ict
