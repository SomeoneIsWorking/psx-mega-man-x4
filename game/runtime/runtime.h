#pragma once

#include "debug_menu.h"
#include "game_runtime.h"
#include "stock_dma_callbacks.h"
#include "stock_libcd.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"
#include "widescreen_controller.h"

namespace x4 {

// Process-lifetime owner of Mega Man X4: replays crt0 and the gameMain prefix, then x4::frame::FrameDriver owns
// each field. Retail cadence is already 60 fps, so nothing is interpolated.
class Runtime final : public psx::game::GameRuntime {
public:
  Runtime();

  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  // Two with co-op on: pad 2 joins and drives player 2.
  std::uint32_t padPorts() const override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  const psx::ui::MenuSkin *menuSkin() const override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }
  psx::state::NativeStatePort *nativeState(Core &core) const override;
  void reportRun(Core &core) const override;
  const psx::game::HostIdentity *hostIdentity() const override;
  bool quickSaves() const override {
    return true;
  }
  bool quickSaveReady(Core &core) const override;
  bool autosaves() const override {
    return true;
  }

private:
  psx::hle::StockVSync vsync_;
  psx::hle::StockDmaCallbacks dmaCallbacks_;
  psx::cd::StockLibcd libcd_;
  psx::input::StockPadBuffers pad_;
  WidescreenPolicy widescreenPolicy_;
  DebugMenu debugMenu_;
};

} // namespace x4
