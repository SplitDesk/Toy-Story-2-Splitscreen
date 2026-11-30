// Installs the players' hooks, system by system (shared.hpp lists the files).

#include "mod/players.hpp"

#include "mod/levels/levels.hpp"
#include "mod/players/shared.hpp"

namespace ts2::players {

bool install(const Config& cfg) {
    g.joinOnPlayerOne = cfg.joinOnPlayerOne;
    g.coopMissions = cfg.coopMissions;
    return installParticles(cfg.watchParticles) && installContext() && installWorld() && installScript(cfg.watchVars) &&
           levels::install() && installHud() && installPause() && installLives(cfg.watchHurt) && installSound() &&
           installFade() && installViews() && installVisor() && installRain() && installFrame(cfg.watchSurface);
}

}  // namespace ts2::players
