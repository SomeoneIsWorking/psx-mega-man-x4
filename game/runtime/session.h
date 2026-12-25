// Mega Man X4's per-Core state, created with each Game.
#pragma once

#include "activity_window.h"
#include "background_tiles.h"
#include "bios_threads.h"
#include "coop.h"
#include "fast_wait.h"
#include "game_runtime.h"
#include "movie_cleanup.h"
#include "music_stream.h"
#include "options_menu.h"
#include "player/void_out.h"
#include "saves_page.h"
#include "sequence_skip.h"
#include "stage_autosave.h"
#include "stage_warp.h"
#include "text_fonts.h"
#include "title_menu.h"
#include "title_state.h"
#include "widened_objects.h"
#include "widescreen_controller.h"

class Core;

namespace psx::cd {
class StockLibcd;
}

namespace x4 {

class Session final : public psx::game::TitleSessionState {
public:
  Session(Core &core, const psx::cd::StockLibcd &stockLibcd)
      : libcd(stockLibcd), biosThreads(core),
        titleState(biosThreads, widescreen, scannedMargins, movieCleanup, musicStream, coop), movieCleanup(core),
        musicStream(core), stageWarp(core), textGlyphs(core) {}

  // The runtime's libcd; the title's CD wrappers call its bodies.
  const psx::cd::StockLibcd &libcd;
  bios_threads::Service biosThreads;
  WidescreenController widescreen;
  activity::ScannedMargins scannedMargins;
  TitleState titleState;
  fast_wait::State fastWait;
  movie_cleanup::State movieCleanup;
  music_stream::State musicStream;
  background::MarginBatch marginBatch;
  cull::WidenedObjects widenedObjects;
  sequence_skip::SequenceSkip sequenceSkip;
  StageWarp stageWarp;
  save::StageAutosave stageAutosave;
  coop::Coop coop;
  void_out::VoidOut voidOut;
  text_fonts::Glyphs textGlyphs;
  options_menu::OptionsMenu optionsMenu;
  saves_page::SavesPage savesPage;
  title_menu::TitleMenu titleMenu;
};

Session &session(Core &core);
const Session &session(const Core &core);

// The session libcd's CdSync and CdControl bodies, as guest-body leaves for the CD wrappers.
void stockCdSync(Core *core);
void stockCdControl(Core *core);

} // namespace x4
