#include "page.h"

void Schema::put(const std::string &key, const std::string &val) {
  size_t hash = std::hash<std::string>{}(key);
  for (auto &item : vp) {
    if (item.first == hash) {
      item.second = val;
      return;
    }
  }
  vp.emplace_back(hash, val);
}

bool Schema::contains(const std::string &key) const {
  size_t hash = std::hash<std::string>{}(key);
  for (auto &item : vp) {
    if (item.first == hash) {
      return true;
    }
  }
  return false;
}

bool Schema::contains_then_store(const std::string &key) {
  size_t hash = std::hash<std::string>{}(key);
  for (auto &item : vp) {
    if (item.first == hash) {
      find_res = item.second;
      return true;
    }
  }
  return false;
}

std::optional<std::string> Schema::find(const std::string &key) const {
  size_t hash = std::hash<std::string>{}(key);
  for (auto &item : vp) {
    if (item.first == hash) {
      return item.second;
    }
  }
  return {};
}

Strings Schema::get_all(const Schemas &ss, const std::string &key) {
  Strings entries{};
  for (const Schema &s : ss) {
    auto val = s.find(key);
    if (not val.has_value())
      continue;

    entries.push_back(val.value());
  }
  return entries;
}

bool Schema::hasPage() { return pid != -1; }
