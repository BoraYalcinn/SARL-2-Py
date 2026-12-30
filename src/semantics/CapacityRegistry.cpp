
/*
AI use: written by me but most of the snippets suggested by Claude  in a web chat are used, adapted and tested by me (see README, "Use of AI").
*/

#include "CapacityRegistry.h"

void CapacityRegistry::add(CapacityInfo info) {
    capacities_[info.name] = std::move(info);
}

const CapacityInfo *CapacityRegistry::find(const std::string &capacityName) const {
    // map::find returns an iterator ,not a pointer
    auto it = capacities_.find(capacityName);

    // end() means "not found"
    if (it == capacities_.end()) {
        return nullptr;
    }
    return &it->second; // it->first = key, it->second = value (CapacityInfo); return its address, no copy
}

const CapacityMember *CapacityRegistry::findMember(const std::string &capacityName,const std::string &memberName) const {
    // return nullptr if capacity is not found
    const CapacityInfo *capacity = find(capacityName);
    if (capacity == nullptr) {
        return nullptr;
    }
    // iterate on members and return when found
    for (const auto &member : capacity->members) {
        if (member.name == memberName) {
            return &member;
        }
    }
    // return nullptr otherwise
    return nullptr;
}

std::optional<std::string> CapacityRegistry::findProvider(const std::string &memberName,const std::vector<std::string> &usedCapacities) const {
    // iterate on usedCapacities and search for it if found return the name of the used Capacity
    for(std::string usedCapacityName : usedCapacities){
        if(findMember(usedCapacityName,memberName) != nullptr){
            return usedCapacityName;
        }
    }
    return std::nullopt;
}