/* mspinel_ssl_socket.h on ESP-IDF: the certificate bundle in flash
   (CONFIG_MBEDTLS_CERTIFICATE_BUNDLE) */
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "mspinel_ssl_socket.h"

int mspinel_ssl_roots(struct mbedtls_ssl_config *conf) {
  /* it logs every verdict; the exception carries the refusals */
  esp_log_level_set("esp-x509-crt-bundle", ESP_LOG_NONE);
  return esp_crt_bundle_attach(conf);
}
