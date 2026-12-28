/**
 * @file web_pages.h
 * @brief HTML pages served by the web interface (plain C strings).
 *
 * Kept in one place so `web_server.c` only deals with HTTP plumbing.
 * The live view is loaded from the dedicated stream server (STREAM_PORT)
 * so that streaming never blocks the shoot button on port 80; if that
 * connection fails, the page falls back to refreshing /capture.
 */
#pragma once

#include "app_config.h"

/** @brief Stringify helper so the stream port stays in sync with app_config.h. */
#define HTML_STR_(x) #x
/** @brief Stringify helper so the stream port stays in sync with app_config.h. */
#define HTML_STR(x) HTML_STR_(x)

/** @brief Shared stylesheet of the two pages. */
#define HTML_STYLE \
    "<style>" \
    "body{font-family:system-ui,sans-serif;margin:0;background:#111;color:#eee}" \
    "header{background:#1d2733;padding:12px 18px;display:flex;gap:16px;align-items:center}" \
    "header h1{font-size:18px;margin:0}" \
    "nav a{color:#8ecbff;text-decoration:none;margin-right:12px}" \
    "main{padding:18px;max-width:760px;margin:0 auto}" \
    "img{max-width:100%;background:#000;border:1px solid #333;border-radius:6px}" \
    "button{background:#2f81f7;border:0;color:#fff;padding:12px 22px;" \
    "font-size:17px;border-radius:8px;cursor:pointer}" \
    "button:active{background:#1f5fbf}" \
    ".card{background:#1a222c;border-radius:10px;padding:16px;margin:14px 0}" \
    "#status{margin-left:12px;color:#9fe6a0}" \
    "</style>"

/**
 * @brief Live view + shutter page (GET /).
 *
 * The live `<img>` element is fed by the MJPEG stream on STREAM_PORT;
 * onerror falls back to a /capture refresh loop so the page always shows
 * something.
 */
#define HTML_INDEX \
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\">" \
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" \
    "<title>ESP32-CAM Photo</title>" HTML_STYLE "</head><body>" \
    "<header><h1>ESP32-CAM Photo</h1>" \
    "<nav><a href=\"/\">Live</a><a href=\"/last\">Last image</a></nav></header>" \
    "<main>" \
    "<div class=\"card\"><h2>Live view</h2>" \
    "<img id=\"live\" src=\"data:,\" alt=\"live view\">" \
    "</div>" \
    "<div class=\"card\"><h2>Shutter</h2>" \
    "<button type=\"button\" onclick=\"shoot()\">&#128248; Take photo</button>" \
    "<span id=\"status\"></span></div>" \
    "</main>" \
    "<script>" \
    "var live=document.getElementById('live');" \
    "live.onerror=function(){this.onerror=null;var i=this;" \
    "(function f(){i.src='/capture?t='+Date.now();setTimeout(f,700);})();};" \
    "live.src='http://'+location.hostname+':" HTML_STR(STREAM_PORT) "/stream';" \
    "function shoot(){" \
    "  document.getElementById('status').textContent='capturing...';" \
    "  fetch('/shoot',{method:'POST'})" \
    "   .then(r=>r.json())" \
    "   .then(j=>{document.getElementById('status').textContent=" \
    "     j.status==='ok' ? 'photo saved' : 'error: '+j.status;})" \
    "   .catch(e=>{document.getElementById('status').textContent='error: '+e;});" \
    "}" \
    "</script></body></html>"

/** @brief Last saved image page (GET /last). */
#define HTML_LAST \
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\">" \
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" \
    "<title>Last image</title>" HTML_STYLE "</head><body>" \
    "<header><h1>ESP32-CAM Photo</h1>" \
    "<nav><a href=\"/\">Live</a><a href=\"/last\">Last image</a></nav></header>" \
    "<main>" \
    "<div class=\"card\"><h2>Last saved image</h2>" \
    "<img src=\"/last.jpg\" alt=\"last image\">" \
    "<p><button type=\"button\" onclick=\"location.reload()\">&#8635; Refresh</button> " \
    "<button type=\"button\" onclick=\"shoot()\">&#128248; Take photo</button>" \
    "<span id=\"status\"></span></p></div>" \
    "</main>" \
    "<script>" \
    "function shoot(){" \
    "  document.getElementById('status').textContent='capturing...';" \
    "  fetch('/shoot',{method:'POST'}).then(r=>r.json())" \
    "   .then(j=>{if(j.status==='ok')location.reload();" \
    "             else document.getElementById('status').textContent='error: '+j.status;})" \
    "   .catch(e=>{document.getElementById('status').textContent='error: '+e;});" \
    "}" \
    "</script></body></html>"
