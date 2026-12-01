#include "mock.h"
#include "ota.h"
#include "ota_version.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static int s_calls, s_last_progress, s_progress_calls;
static ota_check_result_t s_expected;
static void result_cb(ota_check_result_t result, const char *version, const char *change,
                      const char *url, const char *date, void *ctx)
{
    assert(ctx == &s_calls && result == s_expected);
    if (result == OTA_CHECK_UPDATE_AVAILABLE) {
        assert(!strcmp(version, "0.2.0"));
        assert(!strcmp(url, "https://example.test/app.bin"));
    }
    ++s_calls;
}
static void check(const char *url, ota_check_result_t expected)
{
    s_calls = 0; s_expected = expected;
    ota_check(url, result_cb, &s_calls);
    assert(s_calls == 1);
}
static void progress_cb(int percent, void *ctx)
{
    assert(percent > s_last_progress && percent <= 100);
    if (percent == 0) assert(!ota_perform("https://example.test/app.bin", NULL, NULL));
    s_last_progress = percent; ++s_progress_calls;
}
int main(void)
{
    const char *ordered[] = { "1.0.0-alpha", "1.0.0-alpha.1", "1.0.0-alpha.beta",
        "1.0.0-beta", "1.0.0-beta.2", "1.0.0-beta.11", "1.0.0-rc.1", "1.0.0", "1.10.0" };
    for (unsigned i = 1; i < sizeof(ordered)/sizeof(*ordered); ++i) {
        assert(ota_version_compare(ordered[i-1], ordered[i]) < 0);
        assert(ota_version_compare(ordered[i], ordered[i-1]) > 0);
    }
    assert(!ota_version_compare("1.2.3+build.1", "1.2.3+build.99"));
    assert(!ota_version_compare("1.2", "1.2.0"));
    mock_reset();
    assert(ota_init() == ESP_OK && mock_confirms == 0);
    assert(ota_confirm_running() == ESP_OK && mock_confirms == 1);
    mock_state = ESP_OTA_IMG_VALID;
    assert(ota_confirm_running() == ESP_OK && mock_confirms == 1);
    check(NULL, OTA_CHECK_ERROR_NO_URL);
    check("http://example.test/manifest", OTA_CHECK_ERROR_NETWORK);
    assert(mock_cleanup_count == 0);
    check("https://example.test/manifest", OTA_CHECK_UPDATE_AVAILABLE);
    assert(mock_cleanup_count == 1);
    mock_http_error = 1;
    check("https://example.test/manifest", OTA_CHECK_ERROR_NETWORK);
    mock_http_error = 0; mock_status = 404;
    check("https://example.test/manifest", OTA_CHECK_ERROR_NETWORK);
    mock_status = 200;
    const char *invalid[] = { "[]", "not json", "{}",
        "{\"version\":8,\"url\":\"https://example.test/app.bin\"}",
        "{\"version\":\"0.2.0\",\"url\":1}",
        "{\"version\":\"0.2.0\",\"url\":\"http://example.test/app.bin\"}",
        "{\"version\":\"0.2.0\",\"url\":\"https://example.test/app.bin\"} trailing" };
    for (unsigned i = 0; i < sizeof(invalid)/sizeof(*invalid); ++i) {
        mock_body = invalid[i]; check("https://example.test/manifest", OTA_CHECK_ERROR_PARSE);
    }
    char oversized[5000]; memset(oversized, 'x', sizeof(oversized)-1); oversized[4999] = 0;
    mock_body = oversized;
    check("https://example.test/manifest", OTA_CHECK_ERROR_PARSE);
    mock_body = "{\"version\":\"0.1.0\",\"url\":\"https://example.test/app.bin\"}";
    check("https://example.test/manifest", OTA_CHECK_UP_TO_DATE);

    mock_reset(); mock_supported = false;
    assert(!ota_is_supported() && !ota_perform("https://example.test/app.bin", NULL, NULL));
    mock_supported = true; mock_image_project = "NomadCast";
    assert(!ota_perform("https://example.test/app.bin", NULL, NULL));
    assert(mock_aborts == 1 && mock_finishes == 0);
    mock_reset(); mock_install_error = true;
    assert(!ota_perform("https://example.test/app.bin", NULL, NULL) && mock_aborts == 1);
    mock_reset(); mock_complete = false;
    assert(!ota_perform("https://example.test/app.bin", NULL, NULL) && mock_aborts == 1);
    mock_reset(); mock_finish_error = true;
    assert(!ota_perform("https://example.test/app.bin", NULL, NULL));
    assert(mock_finishes == 1 && mock_aborts == 0);
    mock_reset(); s_last_progress = -1; s_progress_calls = 0;
    assert(ota_perform("https://example.test/app.bin", progress_cb, NULL));
    assert(s_last_progress == 100 && s_progress_calls == 6 && mock_finishes == 1);
    ota_auto_update_check("https://example.test/manifest");
    ota_auto_update_check("https://example.test/manifest");
    assert(mock_task_calls == 2); /* Failed task creation must release its guard. */
    puts("PASS: versions, manifest failures, callback lifetime, partition/project guards, progress, cleanup");
    return 0;
}
