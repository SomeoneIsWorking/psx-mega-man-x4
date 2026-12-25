// Mega Man X4's machine-state section: the host half of the retail task scheduler, the wide view and the margins
// of the last placement scan, whether a movie holds the picture, and player 2.
#pragma once

#include "machine_state.h"

namespace x4 {

namespace bios_threads {
class Service;
}
class WidescreenController;
namespace coop {
class Coop;
}
namespace activity {
class ScannedMargins;
}
namespace movie_cleanup {
class State;
}
namespace music_stream {
class State;
}

class TitleState final : public psx::state::NativeStatePort {
public:
  TitleState(bios_threads::Service &threads,
             WidescreenController &widescreen,
             activity::ScannedMargins &scanned,
             movie_cleanup::State &movie,
             music_stream::State &music,
             coop::Coop &coop)
      : threads_(threads), widescreen_(widescreen), scanned_(scanned), movie_(movie), music_(music), coop_(coop) {}

  // Renaming the section is a format change.
  [[nodiscard]] const char *sectionName() const override {
    return "x4.tasks";
  }
  // 4: the view carries its room, its bar veils and the world it has shown. 5: a movie holds the picture.
  // 6: player 2.
  [[nodiscard]] std::uint32_t version() const override {
    return 6;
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
  movie_cleanup::State &movie_;
  music_stream::State &music_;
  coop::Coop &coop_;
  bool movieStreaming_ = false;
};

} // namespace x4
