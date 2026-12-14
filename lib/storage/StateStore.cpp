#include "StateStore.h"

namespace {
constexpr const char* kNamespace = "heater";
constexpr const char* kKey = "state";
constexpr uint8_t kVersion = 1;  // 保存形式を変えたら上げる

struct Record {
  uint8_t version;
  PersistedState state;
};
}  // namespace

void StateStore::begin() { prefs_.begin(kNamespace, false); }

bool StateStore::load(PersistedState& out) {
  Record r;
  if (prefs_.getBytesLength(kKey) != sizeof(r)) return false;
  prefs_.getBytes(kKey, &r, sizeof(r));
  if (r.version != kVersion) return false;
  out = r.state;
  saved_ = r.state;
  hasSaved_ = true;
  return true;
}

void StateStore::saveIfChanged(const PersistedState& s) {
  if (hasSaved_ && s == saved_) return;
  Record r{kVersion, s};
  prefs_.putBytes(kKey, &r, sizeof(r));
  saved_ = s;
  hasSaved_ = true;
}
