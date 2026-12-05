#include "defeed.h"
#include "global.h"
#include "sb.h"
#include "ui.h"

namespace UI {

using namespace ftxui;

ListPage::ListPage(const Schemas &ss) {
  pid = PCB::create(ss);
  if (pid == 0) {
    PageCtx &pcx = PCB::getRefTo(pid);
    pcx.entry_key = "display";
    pcx.entries = Schema::get_all(ss, pcx.entry_key);
    update_entries(pcx.entries);
  } else {
    Utils::Assert(0, "TBD: new list page instance for Page_ID > 0");
  }
  Component pg = Menu(&this->entries, &selected, Page::menu_style());
  Add(pg);
}

Element ListPage::OnRender() {
  Dimensions dims = ftxui::Terminal::Size();
  int pg_size = dims.dimy - (DefeedCtx::show_logs ? 11 : 2);
  return Render() | vscroll_indicator | yframe |
         size(ftxui::HEIGHT, ftxui::LESS_THAN, pg_size);
}

void ListPage::update_entries(const PageID pid, const std::string &entry_key) {
  this->pid = pid;
  PageCtx &pcx = PCB::getRefTo(pid);
  if (pcx.ss.size() == 0) {
    // NOTE: Try for XML::Node; in which case the pcx.entries is already
    // populated (assumption)
  } else {
    pcx.entry_key = entry_key;
    pcx.entries = Schema::get_all(pcx.ss, pcx.entry_key);
  }
  update_entries(pcx.entries, pcx.selected);
}

void ListPage::update_entries(const Schemas &ss, const std::string &entry_key) {
  pid = PCB::create(ss);
  PageCtx &pcx = PCB::getRefTo(pid);
  pcx.entry_key = entry_key;
  pcx.entries = Schema::get_all(ss, pcx.entry_key);
  sb.append("PCX Entries: " + std::to_string(pcx.entries.size()));
  return update_entries(pcx.entries);
}

void ListPage::update_entries(const Strings &entries, int selected /*0*/) {
  this->selected = selected;
  this->entries = entries;
  this->max_entries = entries.size();
}

} // namespace UI
