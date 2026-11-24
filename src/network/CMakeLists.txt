# HTTP over libcurl, behind the Transport interface.

add_library(comfystudy_network STATIC
  async_http.cpp curl_transport.cpp http_client.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_network PUBLIC
  comfystudy_core comfystudy_asio CURL::libcurl)
