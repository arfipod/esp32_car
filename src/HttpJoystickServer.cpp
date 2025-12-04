#include "HttpJoystickServer.hpp"

#include "esp_http_server.h"
#include "esp_log.h"
#include <cstring>
#include <cstdlib>

#include "DriveControl.hpp"
#include "DriveTypes.hpp"
#include "ServoRegistry.hpp"

static const char *TAG_HTTP = "HttpJoystick";

// Main page: forward / turn sliders
static const char HTML_PAGE[] =
    R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8" />
  <title>ESP32 Car Joystick</title>
  <style>
    body {
      font-family: sans-serif;
      background: #111;
      color: #eee;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      min-height: 100vh;
      margin: 0;
    }
    .container {
      background: #222;
      padding: 16px 24px;
      border-radius: 12px;
      box-shadow: 0 0 12px rgba(0,0,0,0.5);
      max-width: 360px;
      width: 100%;
    }
    h1 {
      font-size: 1.2rem;
      margin-bottom: 8px;
      text-align: center;
    }
    label {
      display: block;
      margin-top: 16px;
      margin-bottom: 4px;
    }
    input[type=range] {
      width: 100%;
    }
    .value {
      font-family: monospace;
      font-size: 0.9rem;
    }
    .hint {
      margin-top: 12px;
      font-size: 0.75rem;
      color: #aaa;
    }
    .link-calib {
      margin-top: 16px;
      text-align: center;
    }
    .link-calib a {
      color: #4af;
      text-decoration: none;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>ESP32 Car Joystick</h1>

    <label for="forward">Forward / Backward</label>
    <input type="range" id="forward" min="-100" max="100" value="0" />
    <div class="value" id="forwardVal">0.00</div>

    <label for="turn">Turn Left / Right</label>
    <input type="range" id="turn" min="-100" max="100" value="0" />
    <div class="value" id="turnVal">0.00</div>

    <div class="hint">
      Drag sliders to drive. Release to center. Dead zone avoids tiny movements.
    </div>

    <div class="link-calib">
      <a href="/calib">Go to calibration page</a>
    </div>
  </div>

<script>
(function() {
  const DEAD_ZONE = 5;
  const MAX_VAL   = 100;

  const fSlider = document.getElementById('forward');
  const tSlider = document.getElementById('turn');
  const fVal    = document.getElementById('forwardVal');
  const tVal    = document.getElementById('turnVal');

  function applyDeadZone(raw) {
    if (Math.abs(raw) < DEAD_ZONE) return 0;
    return raw;
  }

  function toNormalized(raw) {
    // raw in [-100, 100] -> [-1, 1]
    return raw / MAX_VAL;
  }

  function sendCommand(forwardNorm, turnNorm) {
    const url = `/drive?f=${forwardNorm.toFixed(3)}&t=${turnNorm.toFixed(3)}`;
    fetch(url).catch(e => console.error(e));
  }

  function updateAndSend() {
    let fRaw = parseInt(fSlider.value, 10);
    let tRaw = parseInt(tSlider.value, 10);

    fRaw = applyDeadZone(fRaw);
    tRaw = applyDeadZone(tRaw);

    const fNorm = toNormalized(fRaw);
    const tNorm = toNormalized(tRaw);

    fVal.textContent = fNorm.toFixed(2);
    tVal.textContent = tNorm.toFixed(2);

    sendCommand(fNorm, tNorm);
  }

  function attachElastic(slider) {
    ['mouseup', 'touchend', 'touchcancel', 'mouseleave'].forEach(ev => {
      slider.addEventListener(ev, () => {
        slider.value = "0";
        updateAndSend();
      });
    });
  }

  fSlider.addEventListener('input', updateAndSend);
  tSlider.addEventListener('input', updateAndSend);

  attachElastic(fSlider);
  attachElastic(tSlider);
})();
</script>
</body>
</html>
)rawliteral";

// Calibration page for the 4 servos
static const char CALIB_PAGE[] =
    R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8" />
  <title>ESP32 Car Calibration</title>
  <style>
    body {
      font-family: sans-serif;
      background: #111;
      color: #eee;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      min-height: 100vh;
      margin: 0;
    }
    .container {
      background: #222;
      padding: 16px 24px;
      border-radius: 12px;
      box-shadow: 0 0 12px rgba(0,0,0,0.5);
      max-width: 420px;
      width: 100%;
    }
    h1 {
      font-size: 1.2rem;
      margin-bottom: 8px;
      text-align: center;
    }
    table {
      width: 100%;
      border-collapse: collapse;
      margin-top: 12px;
    }
    th, td {
      padding: 4px;
      font-size: 0.85rem;
      text-align: center;
    }
    input[type=range] {
      width: 100%;
    }
    input[type=number] {
      width: 80px;
      background: #111;
      color: #eee;
      border: 1px solid #555;
      border-radius: 4px;
      padding: 2px 4px;
      text-align: right;
    }
    .hint {
      margin-top: 12px;
      font-size: 0.75rem;
      color: #aaa;
    }
    a {
      color: #4af;
      text-decoration: none;
    }
    .back-link {
      margin-top: 12px;
      text-align: center;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1>Servo Calibration</h1>
    <div class="hint">
      Channels: 0=FL, 1=FR, 2=RL, 3=RR. Pulse in microseconds (&micro;s).<br/>
      Move the slider until the wheel is exactly stopped and note the value.
    </div>

    <table>
      <tr>
        <th>Channel</th>
        <th>Label</th>
        <th>Pulse (&micro;s)</th>
        <th>Value</th>
      </tr>
      <tr>
        <td>0</td><td>Front-Left</td>
        <td><input type="range" id="s0" min="1200" max="1800" value="1500" /></td>
        <td><input type="number" id="n0" min="1000" max="2500" value="1500" /></td>
      </tr>
      <tr>
        <td>1</td><td>Front-Right</td>
        <td><input type="range" id="s1" min="1200" max="1800" value="1500" /></td>
        <td><input type="number" id="n1" min="1000" max="2500" value="1500" /></td>
      </tr>
      <tr>
        <td>2</td><td>Rear-Left</td>
        <td><input type="range" id="s2" min="1200" max="1800" value="1500" /></td>
        <td><input type="number" id="n2" min="1000" max="2500" value="1500" /></td>
      </tr>
      <tr>
        <td>3</td><td>Rear-Right</td>
        <td><input type="range" id="s3" min="1200" max="1800" value="1500" /></td>
        <td><input type="number" id="n3" min="1000" max="2500" value="1500" /></td>
      </tr>
    </table>

    <div class="hint">
      Typical stop is around 1500 &micro;s, but each motor may differ slightly.
    </div>

    <div class="back-link">
      <a href="/">Back to joystick</a>
    </div>
  </div>

<script>
(function() {
  function clamp(val, min, max) {
    return Math.min(max, Math.max(min, val));
  }

  function sendPulse(ch, us) {
    const url = `/calib_set?ch=${ch}&us=${us.toFixed(0)}`;
    fetch(url).catch(e => console.error(e));
  }

  function bindChannel(ch) {
    const s = document.getElementById('s' + ch);
    const n = document.getElementById('n' + ch);

    function updateFromSlider() {
      const us = parseInt(s.value, 10);
      n.value = us;
      sendPulse(ch, us);
    }

    function updateFromNumber() {
      let us = parseInt(n.value, 10);
      if (isNaN(us)) us = 1500;
      us = clamp(us, 1000, 2500);
      n.value = us;

      // Adjust slider range if necessary
      if (us < parseInt(s.min, 10)) s.min = us;
      if (us > parseInt(s.max, 10)) s.max = us;
      s.value = us;

      sendPulse(ch, us);
    }

    s.addEventListener('input', updateFromSlider);
    n.addEventListener('change', updateFromNumber);
  }

  bindChannel(0);
  bindChannel(1);
  bindChannel(2);
  bindChannel(3);
})();
</script>
</body>
</html>
)rawliteral";

// Handlers

static esp_err_t root_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, HTML_PAGE, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t calib_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, CALIB_PAGE, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t drive_get_handler(httpd_req_t *req)
{
    char query[128];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK)
    {
        ESP_LOGW(TAG_HTTP, "No query string in /drive");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    char buf[32];
    float f = 0.0f;
    float t = 0.0f;

    if (httpd_query_key_value(query, "f", buf, sizeof(buf)) == ESP_OK)
    {
        f = strtof(buf, nullptr);
    }
    if (httpd_query_key_value(query, "t", buf, sizeof(buf)) == ESP_OK)
    {
        t = strtof(buf, nullptr);
    }

    if (f < -1.0f)
        f = -1.0f;
    if (f > 1.0f)
        f = 1.0f;
    if (t < -1.0f)
        t = -1.0f;
    if (t > 1.0f)
        t = 1.0f;

    DriveCommand cmd;
    cmd.forward = f;
    cmd.turn = t;
    cmd.origin = DriveOrigin::Joystick;

    esp_err_t err = DriveControl::instance().post(cmd, 0);
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG_HTTP,
                 "Failed to enqueue drive cmd: %s",
                 esp_err_to_name(err));
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    const char *resp = "OK";
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// /calib_set?ch=0&us=1500
static esp_err_t calib_set_get_handler(httpd_req_t *req)
{
    char query[128];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK)
    {
        ESP_LOGW(TAG_HTTP, "No query string in /calib_set");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    char buf[32];
    int ch = -1;
    float us = 1500.0f;

    if (httpd_query_key_value(query, "ch", buf, sizeof(buf)) == ESP_OK)
    {
        ch = std::atoi(buf);
    }
    if (httpd_query_key_value(query, "us", buf, sizeof(buf)) == ESP_OK)
    {
        us = strtof(buf, nullptr);
    }

    if (ch < 0 || ch > 3)
    {
        ESP_LOGW(TAG_HTTP, "Invalid channel in /calib_set: %d", ch);
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid channel");
        return ESP_FAIL;
    }

    // Clamp pulse to a safe range
    if (us < 1000.0f)
        us = 1000.0f;
    if (us > 2500.0f)
        us = 2500.0f;

    Servo360 *servo = ServoRegistry::get(static_cast<std::size_t>(ch));
    if (!servo)
    {
        ESP_LOGW(TAG_HTTP, "Servo not registered for channel %d", ch);
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    esp_err_t err = servo->setRawPulseUS(us);
    if (err != ESP_OK)
    {
        ESP_LOGW(TAG_HTTP,
                 "Failed to set pulse ch=%d us=%.1f: %s",
                 ch, us, esp_err_to_name(err));
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    const char *resp = "OK";
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_send(req, resp, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t start_http_joystick_server()
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;

    httpd_handle_t server = nullptr;
    esp_err_t ret = httpd_start(&server, &config);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_HTTP,
                 "Failed to start HTTP server: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    httpd_uri_t root_uri = {};
    root_uri.uri = "/";
    root_uri.method = HTTP_GET;
    root_uri.handler = root_get_handler;
    root_uri.user_ctx = nullptr;
    httpd_register_uri_handler(server, &root_uri);

    httpd_uri_t drive_uri = {};
    drive_uri.uri = "/drive";
    drive_uri.method = HTTP_GET;
    drive_uri.handler = drive_get_handler;
    drive_uri.user_ctx = nullptr;
    httpd_register_uri_handler(server, &drive_uri);

    httpd_uri_t calib_uri = {};
    calib_uri.uri = "/calib";
    calib_uri.method = HTTP_GET;
    calib_uri.handler = calib_get_handler;
    calib_uri.user_ctx = nullptr;
    httpd_register_uri_handler(server, &calib_uri);

    httpd_uri_t calib_set_uri = {};
    calib_set_uri.uri = "/calib_set";
    calib_set_uri.method = HTTP_GET;
    calib_set_uri.handler = calib_set_get_handler;
    calib_set_uri.user_ctx = nullptr;
    httpd_register_uri_handler(server, &calib_set_uri);

    ESP_LOGI(TAG_HTTP, "HTTP joystick server started on port %d",
             config.server_port);
    return ESP_OK;
}
