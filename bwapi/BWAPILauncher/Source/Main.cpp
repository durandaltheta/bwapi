
#include "BWAPI/GameImpl.h"
#include "BW/BWData.h"

#include <cstdio>
#include <cstdlib>

int main() {
  // setup the hce environment and hold onto the hce::lifecycle pointer
  auto lf = hce::initialize();

  BW::sacrificeThreadForUI([]{

    // Honor the idea in the name sacrificeThreadForUI that this thread is
    // going to be heavy and there's lots of hidden blocking operations. Make 
    // our own scheduler that won't get scheduled on by anything else and take 
    // the (tiny) communication hit from talking to the global 
    // scheduler/threadpool.
    auto slf = hce::scheduler::make();

    auto awt = slf->get_scheduler().schedule([]() -> hce::co<int> {
      try {
        BW::GameOwner gameOwner;

        // Start the OpenBW module if a path is given.
        const char* module_path = std::getenv("OPENBW_MODULE_PATH");
        const char* data_path = std::getenv("OPENBW_MPQ_PATH");
        if (module_path && *module_path) {
          gameOwner.startOpenBWModule(module_path, data_path ? data_path : ".", "");
        }

        gameOwner.setPrintTextCallback([](const char* str) {
          std::string s;
          while (*str) {
            char c = *str++;
            if ((unsigned)c >= 0x20 || c == 9 || c == 10 || c == 13) s += c;
          }
          printf("%s\n", s.c_str());
        });

        BWAPI::BroodwarImpl_handle h(gameOwner.getGame());

        do {
          h->autoMenuManager.startGame();

          while (!h->bwgame.gameOver()) {
            h->update();
            co_await hce::schedule(h->bwgame.nextFrame());

            if (!h->externalModuleConnected) {
              printf("No module loaded, exiting\n");
              co_return 1;
            }
          }
          h->update();
          h->onGameEnd();
          co_await hce::schedule(h->bwgame.leaveGame());
        } while (!h->bwgame.gameClosed() && h->autoMenuManager.autoMenuRestartGame != "" && h->autoMenuManager.autoMenuRestartGame != "OFF");
        co_return 0;
      } catch (const std::exception& e) {
        printf("Error: %s\n", e.what());
        co_return 1;
      }
    }());

    // operator int() waits for the coroutine and returns its result.
    return (int)awt;
  });

  return 0;
}
