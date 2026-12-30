#include "WiFiCommon.h"
#include "WebServer.h"

#define WIFI_SSID     "SW3-BE88U"
#define WIFI_PASSWORD "12345678"

typedef enum {
    WHEEL_RIGHT_REAR = 0,
    WHEEL_RIGHT_FRONT = 1,
    WHEEL_LEFT_FRONT = 2,
    WHEEL_LEFT_REAR = 3,
    WHEEL_MAX = 4,
} Wheel_t;

static const uint8_t wheel_gpio[WHEEL_MAX] = {
    2,
    3,
    4,
    5,
};

/* Each wheel has only one control line: HIGH runs, LOW stops.
 * If the motor driver is active-low, swap the two macros below. */
#define WHEEL_ON     HIGH
#define WHEEL_OFF    LOW

typedef enum {
    CAR_STOP = 0,
    CAR_FORWARD,
    CAR_BACK,
    CAR_LEFT,
    CAR_RIGHT,
} CarCmd_t;

/* While a button is held the web page posts a command every 150ms;
 * the car stops automatically if no command is received for 600ms. */
#define CMD_TIMEOUT_MS 600

static volatile CarCmd_t target_cmd = CAR_STOP;
static volatile uint32_t last_cmd_ms = 0;

WebServer ws;

/* Start or stop a single wheel */
static void wheel_set(uint8_t pin, bool on) {
    digitalWrite(pin, on ? WHEEL_ON : WHEEL_OFF);
}

/* Drive the four wheels according to the command.
 * A single-pin motor cannot reverse, so "back" is treated as stop;
 * left/right turns are done by driving only one side of the wheels. */
static void car_apply(CarCmd_t cmd) {
    bool right = false;
    bool left = false;

    switch(cmd) {
        case CAR_FORWARD:
            right = true;
            left = true;
            break;
        case CAR_LEFT:      /* right wheels run, left wheels stop -> turn left */
            right = true;
            break;
        case CAR_RIGHT:     /* left wheels run, right wheels stop -> turn right */
            left = true;
            break;
        case CAR_BACK:
        case CAR_STOP:
        default:
            break;
    }

    wheel_set(wheel_gpio[WHEEL_RIGHT_REAR], right);
    wheel_set(wheel_gpio[WHEEL_RIGHT_FRONT], right);
    wheel_set(wheel_gpio[WHEEL_LEFT_FRONT], left);
    wheel_set(wheel_gpio[WHEEL_LEFT_REAR], left);
}

static const char INDEX_HTML[] =
"<!DOCTYPE html>\n"
"<html lang=\"en\">\n"
"<head>\n"
"<meta charset=\"utf-8\">\n"
"<meta name=\"viewport\" content=\"width=device-width,initial-scale=1,user-scalable=no\">\n"
"<title>WiFi Car Control</title>\n"
"<style>\n"
"html,body{margin:0;height:100%;background:#121212;color:#eee;font-family:sans-serif;"
"overflow:hidden;-webkit-user-select:none;user-select:none;touch-action:none}\n"
".wrap{height:100%;display:flex;flex-direction:column;align-items:center;"
"justify-content:center;gap:18px}\n"
"h1{font-size:18px;font-weight:400;color:#888;margin:0}\n"
".pad{display:grid;grid-template-columns:repeat(3,88px);grid-template-rows:repeat(3,88px);gap:12px}\n"
"button{width:88px;height:88px;border:0;border-radius:18px;background:#2a2a2a;color:#eee;"
"font-size:26px;touch-action:none;transition:background .1s,transform .1s}\n"
"button.on{background:#0a84ff;transform:scale(.95)}\n"
"#up{grid-area:1/2}#left{grid-area:2/1}#stop{grid-area:2/2;background:#3a1f1f;font-size:18px}"
"#right{grid-area:2/3}#down{grid-area:3/2}\n"
"#stop.on{background:#ff453a}\n"
".tip{font-size:13px;color:#666}\n"
"</style>\n"
"</head>\n"
"<body>\n"
"<div class=\"wrap\">\n"
"<h1>WiFi Car</h1>\n"
"<div class=\"pad\">\n"
"<button id=\"up\" data-cmd=\"forward\">&#9650;</button>\n"
"<button id=\"left\" data-cmd=\"left\">&#9664;</button>\n"
"<button id=\"stop\" data-cmd=\"stop\">Stop</button>\n"
"<button id=\"right\" data-cmd=\"right\">&#9654;</button>\n"
"<button id=\"down\" data-cmd=\"back\">&#9660;</button>\n"
"</div>\n"
"<div class=\"tip\">Hold a button to move, release to stop</div>\n"
"</div>\n"
"<script>\n"
"var cur=null,timer=null;\n"
"function post(cmd){fetch('/control',{method:'POST',headers:{'Content-Type':'text/plain'},"
"body:cmd}).catch(function(){});}\n"
"function end(){if(timer){clearInterval(timer);timer=null;}"
"if(cur){cur=null;var bs=document.querySelectorAll('button.on');"
"for(var i=0;i<bs.length;i++)bs[i].classList.remove('on');post('stop');}}\n"
"function begin(cmd,el){if(cur===cmd)return;end();cur=cmd;el.classList.add('on');"
"post(cmd);timer=setInterval(function(){post(cmd);},150);}\n"
"var btns=document.querySelectorAll('button');\n"
"for(var i=0;i<btns.length;i++)(function(el){\n"
"var cmd=el.getAttribute('data-cmd');\n"
"el.addEventListener('pointerdown',function(e){e.preventDefault();"
"el.setPointerCapture(e.pointerId);begin(cmd,el);});\n"
"el.addEventListener('pointerup',function(e){e.preventDefault();end();});\n"
"el.addEventListener('pointercancel',end);\n"
"el.addEventListener('lostpointercapture',end);\n"
"})(btns[i]);\n"
"window.addEventListener('blur',end);\n"
"window.addEventListener('pagehide',function(){navigator.sendBeacon('/control','stop');});\n"
"</script>\n"
"</body>\n"
"</html>\n";

int root_handler(void *ctx) {
    WebServer::sendRedirect(ctx, "/index.html");
    return 0;
}

int index_handler(void *ctx) {
    WebServer::send(ctx, INDEX_HTML);
    return 0;
}

/* The web page posts commands periodically while a button is held:
 * forward/back/left/right/stop */
int control_handler(void *ctx) {
    String cmd = WebServer::recvAll(ctx, 1000);
    cmd.trim();

    CarCmd_t target = CAR_STOP;
    if(cmd == "forward") {
        target = CAR_FORWARD;
    } else if(cmd == "back") {
        target = CAR_BACK;
    } else if(cmd == "left") {
        target = CAR_LEFT;
    } else if(cmd == "right") {
        target = CAR_RIGHT;
    }

    target_cmd = target;
    last_cmd_ms = millis();
    log_i("control: %s", cmd.c_str());

    WebServer::send(ctx, "ok");
    return 0;
}

void setup() {
    logSystemInit(115200, LOG_LEVEL_DEBUG);
    log_i("hello car demo");

    for(uint8_t i = 0; i < WHEEL_MAX; i++) {
        pinMode(wheel_gpio[i], OUTPUT);
    }
    car_apply(CAR_STOP);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    if(WiFi.waitForConnectResult(10000) != WL_CONNECTED) {
        log_e("WiFi connect failed, will retry in loop");
    } else {
        log_i("WiFi connected, ip: %s", WiFi.localIP().toString().c_str());
    }

    ws.get("/", root_handler);
    ws.get("/index.html", index_handler);
    ws.post("/control", control_handler);

    if(!ws.start(80)) {
        log_e("WebServer start failed");
        while(true) {
            delay(500);
        }
    }
    log_i("WebServer started, open http://%s/", WiFi.localIP().toString().c_str());

    last_cmd_ms = millis();
}

void loop() {
    static CarCmd_t applied = CAR_STOP;
    static uint32_t retry_ms = 0;

    /* Command timeout protection: stop if the page is gone or idle too long */
    CarCmd_t cmd = target_cmd;
    if(millis() - last_cmd_ms > CMD_TIMEOUT_MS) {
        cmd = CAR_STOP;
    }

    if(cmd != applied) {
        applied = cmd;
        car_apply(cmd);
        log_i("car state -> %d", cmd);
    }

    /* Reconnect WiFi if the connection is lost */
    if(WiFi.status() != WL_CONNECTED && millis() - retry_ms > 5000) {
        retry_ms = millis();
        log_w("WiFi disconnected, reconnecting...");
        WiFi.reconnect();
    }

    delay(10);
}
