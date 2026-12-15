// Mega Man X4's machine-state section: the host half of the retail task scheduler, the wide view and the margins
// of the last placement scan.
#pragma once

#include "machine_state.h"

namespace x4 {

namespace bios_threads {
class Service;
}
class WidescreenController;
namespace activity {
class ScannedMargins;
}

class TitleState final : public psx::state::NativeStatePort {
public:
  TitleState(bios_threads::Service &threads, WidescreenController &widescreen, activity::ScannedMargins &scanned)
      : threads_(threads), widescreen_(widescreen), scanned_(scanned) {}

  // Renaming the section is a format change.
  [[nodiscard]] const char *sectionName() const override {
    return "x4.tasks";
  }
  // 4: the view carries its room, its bar veils and the world it has shown.
  [[nodiscard]] std::uint32_t version() const override {
    return 4;
  }
  [[nodiscard]] std::uint32_t oldestVersion() const override {
    return 3;
  }
  bool save(psx::platform::BlobWriter &out, std::string &error) const override;
  bool load(psx::platform::BlobReader &in, std::string &error) override;
  bool loadVersion(psx::platform::BlobReader &in, std::uint32_t fileVersion, std::string &error) override;
  void restored(Core &core) override;

private:
  bios_threads::Service &threads_;
  WidescreenController &widescreen_;
  activity::ScannedMargins &scanned_;
};

} // namespace x4
