#include "runtime/runtime.h"

#include "activity_window.h"
#include "auto_charge.h"
#include "background_overrides.h"
#include "bios_threads.h"
#include "coop.h"
#include "crt0_boot.h"
#include "cull_overrides.h"
#include "display_init.h"
#include "enhancement_gate.h"
#include "enhancements.h"
#include "frame/frame_driver.h"
#include "gpu_timeout.h"
#include "guest_execution.h"
#include "hud_overrides.h"
#include "layer_objects.h"
#include "lives.h"
#include "megamanx4_menu_skin.h"
#include "menu_backdrop.h"
#include "movie_cleanup.h"
#include "music_stream.h"
#include "native_overrides.h"
#include "options_menu.h"
#include "pad_layout.h"
#include "pause_life.h"
#include "quick_transitions.h"
#include "runtime/controls.h"
#include "runtime/session.h"
#include "sequence_skip_overrides.h"
#include "sprite_data_fixes.h"
#include "stage_autosave.h"
#include "startup_cd.h"
#include "stream_interrupt.h"
#include "stream_startup.h"
#include "text_fonts.h"
#include "title_quad.h"
#include "view_overrides.h"
#include "vram_rect_queue.h"
#include "vsync_sync.h"

#include "core.h"
#include "game.h"

#include <lucent/log.h>
#include <memory>
#include <string>

namespace x4 {
namespace {

constexpr psx::game::Crt0Image kCrt0{.entry = 0x800DAE8Cu};

constexpr psx::game::HostIdentity kHostIdentity{.userDataName = "megamanx4"};

void synchronizePresentation(Core &core) {
  session(core).widescreen.synchronizePresentation(core);
}

void drawFrame(Core &core, std::uint32_t root) {
  session(core).widescreen.veilBars(core, root);
}

void submitFrame(Core &core) {
  session(core).widescreen.submitFrame(core);
}

} // namespace

// The retail libcd stays guest code; its object only lends its bodies to the title's CD wrappers. They record
// what CD_cw 0x800E6E14 would: Setloc bytes 0x8011DD38, Setmode byte 0x8011DD3C and the command byte
// 0x8011DD3D that CdLastCom 0x800E5BF4 returns; the music loop check 0x800168D8 waits on it reading ReadS.
Runtime::Runtime()
    : vsync_({.entry = vsync::kVSync, .queryCounter = vsync::kVblankCounter}),
      dmaCallbacks_(stream_startup::kDmaCallbackTable),
      libcd_({},
             {.lastPositionAddress = 0x8011DD38u, .lastModeAddress = 0x8011DD3Cu, .lastCommandAddress = 0x8011DD3Du},
             0),
      pad_({.slot0Buffer = pad::kSlot0Buffer, .slot1Buffer = pad::kSlot1Buffer}) {}

void Runtime::startProgram(Core &core) {
  psx::game::Crt0Boot{kCrt0}.run(core);
  lucent::info("boot", "executing the finite prefix of gameMain 0x80012024; x4::frame::FrameDriver owns repetition");
  frame::bootPrefix(core);
}

void Runtime::registerOverrides(Game &game) {
  // vsync::serveVSync overrides the entry and answers VSync(<0) through this binding's counter.
  vsync_.bind(game);
  dmaCallbacks_.bind(game);
  libcd_.bind(game);
  bios_threads::install(game);
  display_init::registerOverride(game.core);
  gpu_timeout::registerOverride(game.core);
  vsync::registerOverrides(game.core);
  movie_cleanup::registerOverride(game.core);
  music_stream::registerOverride(game.core);
  startup_cd::registerOverride(game.core);
  stream_interrupt::registerOverride(game.core);
  stream_startup::registerOverride(game.core);
  title_quad::registerOverride(game.core);
  cull::registerOverrides(game.core);
  activity::registerOverrides(game.core);
  view_bounds::registerOverrides(game.core);
  background::registerOverrides(game.core);
  hud::registerOverrides(game.core);
  layer_objects::registerOverrides(game.core);
  menu_backdrop::registerOverrides(game.core);
  sprite_data_fixes::registerOverrides(game.core);
  quick_transitions::registerOverrides(game.core);
  auto_charge::registerOverrides(game.core);
  lives::registerOverrides(game.core);
  void_out::registerOverrides(game.core);
  options_menu::registerOverrides(game.core);
  pause_life::registerOverrides(game.core);
  saves_page::registerOverrides(game.core);
  title_menu::registerOverrides(game.core);
  sequence_skip::registerOverrides(game.core);
  save::StageAutosave::registerOverrides(game.core);
  game.cardAutosave.setHostOnly(true);
  coop::registerOverrides(game.core);
  native_overrides::install(game.core);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(game.core, libcd_);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  Session &state = session(game.core);
  return std::make_unique<frame::FrameDriver>(guest::callWithoutKnownReturn,
                                              frame::FieldServices{.deliverField = vsync::deliverField,
                                                                   .synchronizePresentation = synchronizePresentation,
                                                                   .drawFrame = drawFrame,
                                                                   .submitFrame = submitFrame},
                                              state.movieCleanup,
                                              state.musicStream,
                                              state.biosThreads,
                                              state.stageWarp);
}

bool Runtime::quickSaveReady(Core &core) const {
  return !session(core).savesPage.isOpen();
}

psx::state::NativeStatePort *Runtime::nativeState(Core &core) const {
  return &session(core).titleState;
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  pad_.deliver(core, delivery);
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return x4::titleIntSettings();
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return x4::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return x4::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return x4::touchButtonsShown(core);
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  return x4::escapeStep(core);
}

bool Runtime::skippable(Core &core) const {
  return session(core).movieCleanup.streaming() || sequence_skip::SequenceSkip::skippable(core);
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &megamanx4_menu::skin;
}

std::uint32_t Runtime::padPorts() const {
  return coopOn() ? psx::input::kPadPorts : 1u;
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &widescreenPolicy_;
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core & /*core*/) const {
  return text_fonts::kFonts;
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &session(core).textGlyphs;
}

void Runtime::reportRun(Core &core) const {
  vram_rect::reportCensus("run end");
  bios_threads::from(core).reportCensus("run end");
}

const psx::game::HostIdentity *Runtime::hostIdentity() const {
  return &kHostIdentity;
}

} // namespace x4
