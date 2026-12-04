#pragma once

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "types.h"
#include "xml.h"

// clang-format off
#define XM_Schema_Fields           \
  X(TITLE, "title",      1L << 1)  \
  X(LINK,  "link",       1L << 2)  \
  X(RSS,   "rss",        1L << 3)  \
  X(YT,    "yt",         1L << 4)  \
  X(NLTR,  "newsletter", 1L << 5)  \
  X(CTGRY, "category",   1L << 6)  \
  X(FNAME, "file",       1L << 7)  \
  X(DSPLY, "display",    1L << 8)  \
  /* Others */                     \
  X(OTHER, "",           1L << 31)
// clang-format on

// TODO: Evaluate if Schema can be merged directly with XML; they both do
// effectively the same thing
struct Schema;
using Schemas = std::vector<Schema>;
struct Schema {
  Schema() { m.reserve(10); }

  PageID pid = -1;            // Is a page assoc with the cur schema, if not -1
  UNUSED bool linked = false; // If a link assoc with the cur schema is open
  std::unordered_map<std::string, std::string> m;

  void put(const std::string &key, const std::string &val);
  bool find(const std::string &key) const;
  static Strings get_all(const Schemas &ss, const std::string &key);
  bool hasPage();
};

struct Schema2 {
  Schema2() { vp.reserve(10); }

  PageID pid = -1;            // Is a page assoc with the cur schema, if not -1
  UNUSED bool linked = false; // If a link assoc with the cur schema is open
  std::vector<std::pair<size_t, std::string>> vp;

  // O(n) insertion; but cache-friendly
  inline void put(const std::string &key, const std::string &val) {
    size_t hash = std::hash<std::string>{}(key);
    for (auto &item : vp) {
      if (item.first == hash) {
        item.second = val;
        return;
      }
    }
    vp.emplace_back(hash, val);
  }
  inline bool find(const std::string &key) const {
    size_t hash = std::hash<std::string>{}(key);
    for (auto &item : vp) {
      if (item.first == hash) {
        return true;
      }
    }
    return false;
  }
  inline Strings get_all(const Schemas &ss, const std::string &key) {
    Strings entries{};
    for (const Schema &s : ss) {
      std::unordered_map<std::string, std::string>::const_iterator it =
          s.m.find(key);

      if (it == s.m.end())
        continue;

      entries.push_back(it->second);
    }
    return entries;
  }
  inline bool hasPage() { return pid != -1; }
};

// NOTE: toplevel page always has id = 0
struct PageCtx {
  PageID ppid = -1, pid = -1;

  // A page can either hold ss, or root;
  // Order or evaluation:
  //   if ss.size() == 0 -> root
  Schemas ss{};
  XML::Node root{};

  int selected = 0;
  std::string entry_key = "";
  Strings entries{};
};

namespace PCB {

inline std::vector<PageCtx> pctx{};

inline void init() { pctx.reserve(32); }

// create a page using schemas
PageID create(const Schemas &ss);
PageID create(const Schemas &ss, const std::string &entry_key);

// create a page using schema file name
PageID create(const std::string &fname);

// create a page using rss url, with display as entry_key
PageID create(const std::string url, const std::string &entry_key);

PageCtx &getRefTo(const PageID pid);
Schema &getSchemaAt(const PageID pid, const size_t index);

// For temporary pages
//
// temporary pages have 31st bit set in the PageID
namespace Temp {

UNUSED inline std::unordered_map<PageID, PageCtx> t_pctx{};
inline PageCtx tp{};

// create a temporary page using schema file name
PageID create(const Schemas &ss, const PageID ppid);

bool check(const PageID pid);

}; // namespace Temp

}; // namespace PCB
