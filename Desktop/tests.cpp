#include "alerts.h"
#include <cstdio>
#define CHECK(expr)                                                            \
  if (!(expr)) {                                                               \
    std::fprintf(stderr, "Failed: %s\n", #expr);                               \
    return 1;                                                                  \
  }
int main() {
  CHECK(communityKey("м. Харків та Харківська територіальна громада") ==
        communityKey("Харківська міська громада"))
  CHECK(!parseAlerts("invalid"))
  CHECK(!parseAlerts("{}"))
  CHECK(!parseAlerts(R"({"alerts":[{}]})"))
  CHECK(parseAlerts(R"({"alerts":[]})")->isEmpty())
  auto result = parseAlerts(R"({"alerts":[
      {"regionName":"Куп’янський район","activeAlerts":[{"type":"AIR","activeAlertLevels":[{"alertLevel":"Yellow"}]}]},
      {"regionName":"B","activeAlerts":[{"type":"AIR"},{"type":"AIR","activeAlertLevels":[{"alertLevel":"Orange"}]}]},
      {"regionName":"C","activeAlerts":[{"type":"ARTILLERY"}]}
    ]})");
  CHECK(result && result->size() == 2)
  CHECK(result->value("Куп'янський район") == Threat)
  CHECK(result->value("B") == Alarm)
}
