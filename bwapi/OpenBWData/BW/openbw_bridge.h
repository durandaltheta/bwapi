#pragma once

#include <hce/module.hpp>
#include <hce/channel.hpp>
#include <string>
#include <filesystem>
#include <variant>

#include "openbw_module.h"

namespace bw {

struct openbw_bridge {
	hce::chan<bwgame::command> cmd;
	hce::chan<bwgame::event> evt;
	bwgame::openbw_module_context ctx{};
	hce::awt<int> running;

	openbw_bridge() {
	    // give our channels plenty of buffer
		cmd = hce::chan<bwgame::command>::make(1024);
		evt = hce::chan<bwgame::event>::make(1024);
	}

	void start(const std::string& so_path,
	           const std::string& data_path,
	           const std::string& map_path = {}) {
		ctx.data_path = data_path.c_str();
		ctx.map_path = map_path.empty() ? nullptr : map_path.c_str();
		ctx.cmd = cmd;
		ctx.evt = evt;
		running = hce::module::import(so_path, &ctx);
	}

	hce::co<void> next_frame() {
		co_await cmd.send(bwgame::cmd_next_frame{});
		bwgame::event e;
		co_await evt.recv(e);
	}

	hce::co<void> load_map(const std::string& path, bool initial = true) {
		co_await cmd.send(bwgame::cmd_load_map{path, initial});
		bwgame::event e;
		co_await evt.recv(e);
	}

	hce::co<void> stop() {
		co_await cmd.send(bwgame::cmd_stop{});
		bwgame::event e;
		co_await evt.recv(e);
	}
};

} // namespace bw
