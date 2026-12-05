#include "defeed.h"
#include "global.h"
#include "sb.h"
#include "ui.h"

#include <string>
#include <sys/wait.h>
#include <unistd.h>

namespace UI {

using namespace ftxui;

static void substitue_filename(std::string &str) {
  str = Utils::strStrip(str);
  if (str.empty()) {
    str = DefeedCtx::defeed + "config_export.cpp";
    sb.append("file not specified, using default " + str);
  } else if (str[0] == '~') {
    // TODO: make it like bash, and not just the first char ~
    str.replace(0, 1, DefeedCtx::home);
    sb.append("file specified, using " + str);
  }
}

bool CmdLine::exec(std::string &cmd) {
  // clean the stinky string
  cmd = Utils::strStrip(cmd);
  bool retval = true;

  if (cmd == "log") {
    if ((DefeedCtx::show_logs = not DefeedCtx::show_logs)) {
      parent->log->TakeFocus();
    } else {
      DefeedCtx::shift_focus = true;
    }
  } else if (cmd == "list" or cmd == "ls") {
    // nop
  } else if (cmd.substr(0, 6) == "export") {
    std::string export_file = cmd.substr(6);
    substitue_filename(export_file);
    // TODO: catch for errors while writing config_export.cpp
    DefeedCtx::ConfigWriter cfw{export_file};
    sb.append("Exported current config to " + export_file);
  } else if (cmd.substr(0, 6) == "import") {
    std::string import_file = cmd.substr(6);
    substitue_filename(import_file);
    DefeedCtx::begin_import(import_file);
  } else if (cmd == "q") {
    DefeedCtx::quit = true;
  } else if (cmd == "fetch") {
    parent->begin_fetch();
  } else {
    retval = false;
  }

  cmd = retval ? "" : cmd;
  return retval;
}

CmdLine::CmdLine(UI::App *_Nonnull parent) : parent(parent) {
  Utils::Assert(parent, "CmdLine cannot have nullptr for parent");
}

void CmdLine::set_search_pid(const PageID pid) {
  sb.append("Updated pid");
  this->search_pid = pid;
  this->searched = false;
}

void CmdLine::exit_search(Event ev) {
  if (ev == Event::Return) {
    // If search page only contains 1 entry, open it by default
    if (search_ss.size() == 1) {
      DefeedCtx::switch_request = true;
      DefeedCtx::switch_type = DefeedCtx::SwitchPage::Forward;
      // no need to handle call history explicitly, swtich_request is going to
      // handle it
    } else {
      parent->call_history.push(search_pid);
    }
  } else if (ev == Event::Escape) {
    parent->switch_page(search_pid);
  }
  search_pid = -1;
  search_ss.clear();
  searched = false;
}

Schemas CmdLine::search(const std::string &needle) {
  Utils::Assert(search_pid != -1,
                "Must set search pid before using Search method");

  if (needle.empty()) {
    parent->switch_page(search_pid);
    return {};
  }

  search_ss.clear();
  search_schemas(search_pid, Utils::strToLower(needle));

  std::shared_ptr<ListPage> lipg =
      std::static_pointer_cast<ListPage>(parent->page_list);
  PageID temp_pid = PCB::Temp::create(search_ss, search_pid);
  lipg->update_entries(temp_pid);
  parent->active_pid = temp_pid;
  searched = true;

  return search_ss;
}

void CmdLine::search_schemas(const PageID search_pid,
                             const std::string l_needle) {
  PageCtx &pcx = PCB::getRefTo(search_pid);
  if (pcx.ss.size()) {
    for (Schema &s : pcx.ss) {
      if (s.contains_then_store("display")) {
        std::string display = Utils::strToLower(s.find_res);
        if (display.find(l_needle) != std::string::npos) {
          search_ss.push_back(s);
        }
      }

      if (not s.hasPage() and s.contains_then_store("file")) {
        // TODO: setting schema's pid should be PCB's responsibility
        s.pid = PCB::create(DefeedCtx::defeed + s.find_res);
      }

      if (s.hasPage()) {
        search_schemas(s.pid, l_needle);
      }
    }
  }
  // TODO: Search in xml roots as well, when ss.size == 0
}

bool CmdLine::is_search_success() {
  return not searched ? true : search_ss.size() > 0;
}

} // namespace UI
