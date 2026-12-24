#pragma once

#include "blob_codec.h"
#include "camera_layers.h"
#include "guest_widescreen_projection.h"
#include "view_bounds.h"

#include <cstdint>
#include <string>

class Core;

namespace x4 {

// Process-lifetime policy declaring the requested aspect.
class WidescreenPolicy final : public psx::present::GuestWidescreenProjection {
public:
  psx::present::PresentationAspect presentationAspect(const Core &core) const override;
  psx::present::PictureBeyondBuffer pictureBeyondBuffer(Core &core) const override;
};

class WidescreenController {
public:
  using GuestBody = void (*)(Core *);
  using ProjectionLatch = psx::present::GuestProjectionPlan (*)(Core &, psx::present::GuestProjectionGeometry);

  WidescreenController();
  explicit WidescreenController(ProjectionLatch latch);

  // retailBody is the original guest function run through Lightrec.
  void publishProjection(Core &core, GuestBody retailBody);
  void publishDrawEnvironment(Core &core, GuestBody retailBody);
  void synchronizePresentation(Core &core);

  const psx::present::GuestProjectionPlan &plan() const {
    return plan_;
  }
  // The view and drawn columns each side of the frame being drawn; its record is sealed with the same windows.
  psx::present::RecordWindows windows(Core &core) const;
  // The drawn columns each side of the frame being drawn that lie inside the camera's bounds, where retail would
  // place and keep objects.
  psx::present::HorizontalMargins roomMargins(Core &core) const;
  // The columns each side of the frame being drawn that no fading bar veils.
  psx::present::HorizontalMargins clearMargins(Core &core) const;
  // How far the HUD stands out from its 4:3 place: to those edges, but only at the left while the touch controls show.
  // The life and weapon bars there end above the stick; a boss's bar at the right would lie under the buttons.
  psx::present::HorizontalMargins gaugeMargins(Core &core) const;
  // The frame's ordering table at `root` is about to go to the GPU: a fading bar is drawn over it.
  void veilBars(Core &core, std::uint32_t root) const;
  // The camera layers moved (after FUN_800281E8): the view of the frame now being drawn.
  void stepView(Core &core);
  // The view and the picture last submitted, for the machine state: the view eases toward its bounds, so the
  // restored camera alone does not give it back.
  void saveView(psx::platform::BlobWriter &out) const;
  // A version-3 file has no room, veils or seen world: those start as at a stage entry and the next step recentres.
  bool loadView(psx::platform::BlobReader &in, bool withReach, std::string &error);
  // Columns each layer's retail packets and objects move in the frame being drawn (camera_layers::layerShifts).
  camera_layers::LayerShifts layerShifts(Core &core) const;
  // The frame's ordering table went to the GPU; its record is sealed with this frame's view.
  void submitFrame(Core &core);
  // The view and picture beyond the buffer of the frame last submitted.
  psx::present::PictureBeyondBuffer submittedPicture() const {
    return submitted_;
  }

private:
  // The view of the picture on screen: view_ while the stage is drawn, the fades into and out of the pause menu
  // included, and the plain screen for the menu itself and outside a stage.
  view_bounds::View pictured(Core &core) const;

  ProjectionLatch latch_;
  psx::present::GuestProjectionPlan plan_;
  bool projectionPublished_ = false;
  view_bounds::View view_;
  view_bounds::SeenWorld seen_;
  psx::present::PictureBeyondBuffer submitted_;
};

} // namespace x4
