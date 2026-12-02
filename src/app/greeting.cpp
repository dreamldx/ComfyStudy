#include "app/greeting.h"

#include "app/version.h"

namespace app {

std::string Greeting() { return "ComfyStudy " COMFYSTUDY_VERSION; }

}  // namespace app
