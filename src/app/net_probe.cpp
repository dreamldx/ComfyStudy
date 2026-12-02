#include "app/net_probe.h"

#include <curl/curl.h>

#include <stdexcept>

#include <CLI/CLI.hpp>
#include <glaze/glaze.hpp>

namespace app {

std::string CurlVersion() { return curl_version(); }

std::string JsonRoundTrip(const std::string& text) {
  glz::generic value;  // a JSON value whose shape is not known in advance
  const auto error = glz::read_json(value, text);
  if (error) throw std::runtime_error(glz::format_error(error, text));
  const auto written = glz::write_json(value);
  if (!written) throw std::runtime_error("cannot write the JSON value");
  return *written;
}

std::string NameFromArgs(const std::vector<std::string>& args) {
  CLI::App app;
  std::string name;
  app.add_option("--name", name);
  std::vector<std::string> reversed(args.rbegin(), args.rend());  // CLI11 wants them reversed
  app.parse(reversed);
  return name;
}

}  // namespace app
