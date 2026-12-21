
#include "BWAPI/GameImpl.h"
#include "BW/BWData.h"

#include <cstdio>

int main() {

  BW::sacrificeThreadForUI([]{
    // Honor the idea in the name sacrificeThreadForUI that this thread is 
    // going to be heavy. Make our own scheduler and take the (tiny)
    // communication hit from talking to the global scheduler/threadpool.
    auto lf = hce::scheduler::make();

    return (int)lf->get_scheduler().schedule([]() -> hce::co<int> {
      try {
        BW::GameOwner gameOwner;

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
          h->bwgame.leaveGame();
        } while (!h->bwgame.gameClosed() && h->autoMenuManager.autoMenuRestartGame != "" && h->autoMenuManager.autoMenuRestartGame != "OFF");
        co_return 0;
      } catch (const std::exception& e) {
        printf("Error: %s\n", e.what());
        co_return 1;
      }
    }());
  });

  return 0;
}
