#include "HttpJoystickServer.hpp"

#include "esp_http_server.h"
#include "esp_log.h"
#include <cstring>
#include <cstdlib>

#include "DriveControl.hpp"
#include "DriveTypes.hpp"
#include "ServoRegistry.hpp"

static const char *TAG_HTTP = "HttpJoystick";

// Main page: dual joystick (turn + drive) similar to tank controls
static const char HTML_PAGE[] =
    R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8" />
  <title>ESP32 Tank Joystick</title>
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
      max-width: 560px;
      width: 100%;
    }
    h1 {
      font-size: 1.2rem;
      margin-bottom: 12px;
      text-align: center;
    }
    .joystick-row {
      display: flex;
      gap: 16px;
      justify-content: center;
      flex-wrap: wrap;
    }
    .stick {
      flex: 1 1 220px;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 6px;
    }
    .label {
      font-weight: bold;
      font-size: 0.95rem;
    }
    .joystick {
      width: 200px;
      height: 200px;
      border-radius: 12px;
      background: linear-gradient(135deg, #1d1d1d, #1a1a1a);
      border: 1px solid #444;
      position: relative;
      touch-action: none;
      box-shadow: inset 0 0 8px rgba(0,0,0,0.5);
    }
    .knob {
      width: 70px;
      height: 70px;
      border-radius: 50%;
      background: radial-gradient(circle at 30% 30%, #666, #333);
      border: 1px solid #888;
      position: absolute;
      top: 50%;
      left: 50%;
      transform: translate(-50%, -50%);
      box-shadow: 0 0 10px rgba(0,0,0,0.6);
      transition: transform 0.08s ease-out;
    }
    .value {
      font-family: monospace;
      font-size: 0.9rem;
    }
    .hint {
      margin-top: 12px;
      font-size: 0.8rem;
      color: #aaa;
      text-align: center;
    }
    .hint-small {
      font-size: 0.75rem;
      color: #888;
      text-align: center;
      min-height: 1em;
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
    <h1>ESP32 Tank Joystick</h1>

    <div class="joystick-row">
      <div class="stick">
        <div class="label">Drive</div>
        <div class="joystick" id="driveArea">
          <div class="knob" id="driveKnob"></div>
        </div>
        <div class="value" id="driveVal">0.00</div>
        <div class="hint-small">Drag up/down to drive forward or backward</div>
      </div>
      <div class="stick">
        <div class="label">Turn</div>
        <div class="joystick" id="turnArea">
          <div class="knob" id="turnKnob"></div>
        </div>
        <div class="value" id="turnVal">0.00</div>
        <div class="hint-small">Drag left/right to steer</div>
      </div>
    </div>

    <div class="hint">
      Each stick recenters when released, just like a tank controller. A dead zone prevents tiny unintended movements.
    </div>

    <div class="hint" id="controllerStatus">Gamepad not connected</div>

    <div class="link-calib">
      <button id="connectController" type="button">Connect Bluetooth controller</button>
    </div>

    <div class="link-calib">
      <a href="/calib">Go to the calibration page</a>
    </div>
  </div>

<script>
(function() {
  const DEAD_ZONE = 0.08; // Normalized dead zone (8%)
  const SEND_INTERVAL_MS = 80;

  const driveArea = document.getElementById('driveArea');
  const turnArea  = document.getElementById('turnArea');
  const driveKnob = document.getElementById('driveKnob');
  const turnKnob  = document.getElementById('turnKnob');
  const driveVal  = document.getElementById('driveVal');
  const turnVal   = document.getElementById('turnVal');
  const controllerStatus = document.getElementById('controllerStatus');
  const connectControllerBtn = document.getElementById('connectController');

  let forward = 0;
  let turn = 0;
  let lastSentForward = 0;
  let lastSentTurn = 0;
  let lastSentAt = 0;
  let activeGamepad = null;
  let gamepadLoopHandle = null;

  function clampAbs(v, maxAbs) {
    if (v > maxAbs) return maxAbs;
    if (v < -maxAbs) return -maxAbs;
    return v;
  }

  function sendCommand() {
    const url = `/drive?f=${forward.toFixed(3)}&t=${turn.toFixed(3)}`;
    fetch(url).catch(e => console.error(e));
  }

  function applyDeadZone(v) {
    return Math.abs(v) < DEAD_ZONE ? 0 : v;
  }

  function sendCommandThrottled(forceSend = false) {
    const now = performance.now();
    const changed = Math.abs(forward - lastSentForward) > 0.01 || Math.abs(turn - lastSentTurn) > 0.01;
    if (forceSend || (changed && now - lastSentAt >= SEND_INTERVAL_MS)) {
      lastSentForward = forward;
      lastSentTurn = turn;
      lastSentAt = now;
      sendCommand();
    }
  }

  function updateLabels() {
    driveVal.textContent = forward.toFixed(2);
    turnVal.textContent = turn.toFixed(2);
    updateKnobPositions();
  }

  function setControllerStatus(text, isConnected) {
    controllerStatus.textContent = text;
    controllerStatus.style.color = isConnected ? '#4caf50' : '#aaa';
  }

  function updateKnobPositions() {
    const driveRect = driveArea.getBoundingClientRect();
    const turnRect = turnArea.getBoundingClientRect();

    const driveHalfH = driveRect.height / 2;
    const turnHalfW = turnRect.width / 2;

    const driveOffset = clampAbs(-forward * driveHalfH, driveHalfH);
    const turnOffset = clampAbs(turn * turnHalfW, turnHalfW);

    driveKnob.style.transform = `translate(calc(-50% + 0px), calc(-50% + ${driveOffset}px))`;
    turnKnob.style.transform = `translate(calc(-50% + ${turnOffset}px), calc(-50% + 0px))`;
  }

  function setupJoystick(area, knob, axis, onChange) {
    let active = false;

    function handleMove(ev) {
      if (!active) return;
      const rect = area.getBoundingClientRect();
      const halfW = rect.width / 2;
      const halfH = rect.height / 2;

      let x = ev.clientX - rect.left - halfW;
      let y = ev.clientY - rect.top - halfH;

      x = clampAbs(x, halfW);
      y = clampAbs(y, halfH);

      let norm = 0;
      if (axis === 'vertical') {
        norm = -y / halfH; // up is positive
        y = clampAbs(y, halfH);
        knob.style.transform = `translate(calc(-50% + ${0}px), calc(-50% + ${y}px))`;
      } else {
        norm = x / halfW; // right is positive
        x = clampAbs(x, halfW);
        knob.style.transform = `translate(calc(-50% + ${x}px), calc(-50% + ${0}px))`;
      }

      norm = applyDeadZone(norm);
      onChange(norm);
    }

    function reset() {
      active = false;
      knob.style.transform = 'translate(-50%, -50%)';
      onChange(0);
    }

    area.addEventListener('pointerdown', (ev) => {
      active = true;
      area.setPointerCapture(ev.pointerId);
      handleMove(ev);
    });

    area.addEventListener('pointermove', handleMove);
    area.addEventListener('pointerup', reset);
    area.addEventListener('pointercancel', reset);
    area.addEventListener('pointerleave', reset);
  }

  setupJoystick(driveArea, driveKnob, 'vertical', (val) => {
    forward = val;
    updateLabels();
    sendCommandThrottled(true);
  });

  setupJoystick(turnArea, turnKnob, 'horizontal', (val) => {
    turn = val;
    updateLabels();
    sendCommandThrottled(true);
  });

  function pickGamepad() {
    const pads = navigator.getGamepads ? navigator.getGamepads() : [];
    for (let i = 0; i < pads.length; i++) {
      const gp = pads[i];
      if (gp && gp.connected) {
        activeGamepad = gp.index;
        setControllerStatus(`Controller connected: ${gp.id}`, true);
        return gp;
      }
    }
    activeGamepad = null;
    return null;
  }

  function handleGamepadInput() {
    if (!navigator.getGamepads) {
      setControllerStatus('Gamepad not supported in this browser', false);
      gamepadLoopHandle = null;
      return;
    }

    const pads = navigator.getGamepads();
    const gp = activeGamepad !== null ? pads[activeGamepad] : null;
    const current = gp || pickGamepad();

    if (current) {
      const forwardAxis = current.axes[1] || 0; // left stick vertical
      const turnAxis = (current.axes.length >= 3 ? current.axes[2] : current.axes[0] || 0); // right stick horizontal fallback left stick

      forward = applyDeadZone(-forwardAxis);
      turn = applyDeadZone(turnAxis);
      updateLabels();
      sendCommandThrottled();
      setControllerStatus(`Controller connected: ${current.id}`, true);
    } else {
      setControllerStatus('Waiting for controller... Press a button then click connect.', false);
    }

    gamepadLoopHandle = requestAnimationFrame(handleGamepadInput);
  }

  function ensureGamepadLoop() {
    if (gamepadLoopHandle === null) {
      gamepadLoopHandle = requestAnimationFrame(handleGamepadInput);
    }
  }

  window.addEventListener('gamepadconnected', (ev) => {
    activeGamepad = ev.gamepad.index;
    setControllerStatus(`Controller connected: ${ev.gamepad.id}`, true);
    updateLabels();
    ensureGamepadLoop();
  });

  window.addEventListener('gamepaddisconnected', () => {
    activeGamepad = null;
    setControllerStatus('Gamepad not connected', false);
  });

  connectControllerBtn.addEventListener('click', () => {
    if (!navigator.getGamepads) {
      setControllerStatus('Gamepad not supported in this browser', false);
      return;
    }
    setControllerStatus('Waiting for controller... Press a button then click connect.', false);
    ensureGamepadLoop();
  });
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
