#pragma once
#include <map>
#include <optional>
#include <string>
#include <vector>

enum class MemberKind { Method, Property };

struct ParamInfo {
    std::string name;
    std::string type;
};

struct CapacityMember {
    std::string name;
    MemberKind kind = MemberKind::Method;
    std::vector<ParamInfo> params;   // only for method members
    std::string type;                // return type if not known void
};

struct CapacityInfo {
    std::string name;                      // "Logging"
    std::string packageName;               // "io.sarl.api.core"
    std::vector<std::string> superTypes;   // now they not searched (currently out of my scope)
    std::vector<CapacityMember> members;
};

class CapacityRegistry {
public:

    void add(CapacityInfo info);
    const CapacityInfo *find(const std::string &capacityName) const;
    const CapacityMember *findMember(const std::string &capacityName, const std::string &memberName) const;
    std::optional<std::string> findProvider(const std::string &memberName, const std::vector<std::string> &usedCapacities) const;
    
private:
    std::map<std::string, CapacityInfo> capacities_;
};