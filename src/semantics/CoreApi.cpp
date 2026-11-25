#include "CoreApi.h"

void registerCoreApi(CapacityRegistry &registry) {
    const std::string pkg = "io.sarl.api.core";

    registry.add({"Logging", pkg, {}, {
        {"info",        MemberKind::Method,   {{"message", "Object"}}, ""},
        {"loggingName", MemberKind::Property, {},                      "String"},
    }});

    registry.add({"Schedules", pkg, {}, {
        {"in", MemberKind::Method, {{"delay", "long"}, {"procedure", "Procedure"}}, ""},
        {"every", MemberKind::Method, {{"period", "long"}, {"procedure", "Procedure"}}, ""},
    }});

    registry.add({"Lifecycle", pkg, {}, {
        {"killMe", MemberKind::Method, {}, ""},
    }});

    registry.add({"AtomicInteger", "java.util.concurrent.atomic", {}, {
        {"decrementAndGet", MemberKind::Method, {}, "int"},
        {"incrementAndGet", MemberKind::Method, {}, "int"},
        {"get",MemberKind::Method,{},"int"}
    }});
}
