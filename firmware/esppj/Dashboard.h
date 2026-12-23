#pragma once
#include <Arduino.h>

const char webpage[] PROGMEM = R"ROVER(

<!DOCTYPE html>
<html>
<head>

<meta charset="UTF-8">
<meta name="viewport"
      content="width=device-width, initial-scale=1.0">

<title>Rover Control Station</title>

<style>

* {
    box-sizing: border-box;
}

body {
    margin: 0;
    padding: 20px;
    background: #0b1018;
    color: #eaf1fa;
    font-family: Arial, sans-serif;
}

header {
    max-width: 1100px;
    margin: auto auto 25px;
    border-bottom: 1px solid #304256;
    padding-bottom: 15px;
}

h1 {
    margin-bottom: 6px;
}

h2 {
    font-size: 19px;
}

.subtitle {
    color: #94a3b8;
}

.grid {
    display: grid;
    grid-template-columns: 1.4fr 1fr;
    gap: 16px;
    max-width: 1100px;
    margin: auto;
}

.panel {
    background: #131c28;
    border: 1px solid #304256;
    border-radius: 15px;
    padding: 20px;
    margin-bottom: 16px;
}

.video {
    width: 100%;
    aspect-ratio: 16/9;
    background: #080d13;
    border: 1px solid #304256;
    border-radius: 10px;
    display: flex;
    align-items: center;
    justify-content: center;
    overflow: hidden;
}

.video img {
    width: 100%;
    height: 100%;
    object-fit: contain;
}

input {
    width: 100%;
    margin: 12px 0;
    padding: 12px;
    background: #0b1018;
    color: white;
    border: 1px solid #304256;
    border-radius: 6px;
}

button {
    border: none;
    border-radius: 8px;
    padding: 12px 18px;
    color: white;
    background: #245687;
    font-weight: bold;
    cursor: pointer;
}

.stop {
    background: #ab3045;
    width: 100%;
    margin-top: 12px;
}

.enable {
    background: #187052;
    width: 100%;
}

.joystick {
    width: 240px;
    max-width: 100%;
    aspect-ratio: 1;
    margin: 25px auto;
    border: 2px solid #41556a;
    border-radius: 50%;
    background: radial-gradient(
        circle, #304862, #142437
    );
    position: relative;
    touch-action: none;
    overflow: hidden;
    user-select: none;
}

.knob {
    width: 32%;
    aspect-ratio: 1;
    background: #79a9e5;
    border: 3px solid #c5ddff;
    border-radius: 50%;
    position: absolute;
    left: 50%;
    top: 50%;
    transform: translate(-50%, -50%);
    pointer-events: none;
}

.metrics {
    display: flex;
    gap: 12px;
}

.metric {
    flex: 1;
    text-align: center;
    padding: 13px;
    background: #0b1018;
    border-radius: 10px;
}

.metric strong {
    display: block;
    font-size: 25px;
    color: #55e5ab;
    margin-top: 6px;
}

.radar {
    width: 180px;
    height: 180px;
    margin: 20px auto;
    border-radius: 50%;
    border: 2px solid #32765c;

    background: repeating-radial-gradient(
        circle,
        #091b1a 0px,
        #091b1a 24px,
        #286248 25px,
        #091b1a 26px
    );

    display: flex;
    align-items: center;
    justify-content: center;
}

.radar.active {
    background: repeating-radial-gradient(
        circle,
        #164a36 0px,
        #164a36 24px,
        #55e5ab 25px,
        #164a36 26px
    );

    box-shadow: 0 0 25px #55e5ab55;
}

.centerDot {
    width: 10px;
    height: 10px;
    border-radius: 50%;
    background: #55e5ab;
}

#radarStatus {
    text-align: center;
    color: #55e5ab;
}

small {
    color: #94a3b8;
    line-height: 1.5;
}

@media (max-width: 700px) {
    .grid {
        grid-template-columns: 1fr;
    }
}

</style>
</head>

<body>

<header>

    <h1>ROVER CONTROL STATION</h1>

    <div class="subtitle">
        Radar | Computer Vision | Remote Control
    </div>

    <p id="connection">Connecting...</p>

</header>

<div class="grid">

    <div>

        <div class="panel">

            <h2>Computer Vision</h2>

            <div class="video">

                <img id="camera"
                     alt="OpenCV stream not connected">

            </div>

            <input id="cameraURL"
                   value="http://127.0.0.1:5000/video">

            <button onclick="connectCamera()">

                Connect Camera

            </button>

        </div>

        <div class="panel">

            <h2>Doppler Radar</h2>

            <div class="radar" id="radar">

                <div class="centerDot"></div>

            </div>

            <h3 id="radarStatus">Waiting...</h3>

            <p id="rawRadar">GPIO 34: Unknown</p>

            <small>
                RCWL-0516 stationary motion detection.
                No distance or direction measurement.
            </small>

        </div>

    </div>

    <div class="panel">

        <h2>Drive Control</h2>

        <div class="metrics">

            <div class="metric">

                Left PWM

                <strong id="leftSpeed">0%</strong>

            </div>

            <div class="metric">

                Right PWM

                <strong id="rightSpeed">0%</strong>

            </div>

        </div>

        <div class="joystick" id="joystick">

            <div class="knob" id="knob"></div>

        </div>

        <div class="metrics">

            <div class="metric">

                Steering X

                <strong id="xValue">0</strong>

            </div>

            <div class="metric">

                Throttle Y

                <strong id="yValue">0</strong>

            </div>

        </div>

        <br>

        <button class="enable" onclick="enableDrive()">

            ENABLE DRIVE

        </button>

        <button class="stop" onclick="lockDrive()">

            STOP / LOCK

        </button>

        <p id="driveStatus">Drive locked</p>

        <small>
            Hold and drag joystick to move.
            Release to stop.
            WASD and arrow keys are supported.
        </small>

    </div>

</div>

<script>

let x = 0;
let y = 0;

let enabled = false;
let pointer = null;
let busy = false;
let stopPending = false;
let online = false;

const keys = new Set();

const joystick = document.getElementById("joystick");
const knob = document.getElementById("knob");

function setJoystick(a, b) {

    x = Math.round(Math.max(-255, Math.min(255, a)));

    y = Math.round(Math.max(-255, Math.min(255, b)));

    knob.style.left = (50 + x / 255 * 31) + "%";

    knob.style.top = (50 - y / 255 * 31) + "%";

    document.getElementById("xValue").innerText = x;

    document.getElementById("yValue").innerText = y;
}

function centerJoystick() {

    pointer = null;

    keys.clear();

    setJoystick(0, 0);
}

function enableDrive() {

    if (!online || stopPending) return;

    enabled = true;

    centerJoystick();

    document.getElementById("driveStatus").innerText =
        "Drive enabled";
}

function lockDrive() {

    enabled = false;

    stopPending = true;

    centerJoystick();

    document.getElementById("driveStatus").innerText =
        "Drive locked";

    sendCommand();
}

function calculateJoystick(event) {

    let rect = joystick.getBoundingClientRect();

    let dx = event.clientX -
             (rect.left + rect.width / 2);

    let dy = (rect.top + rect.height / 2) -
             event.clientY;

    let radius = rect.width * 0.31;

    let distance = Math.hypot(dx, dy);

    if (distance > radius) {

        dx = dx * radius / distance;

        dy = dy * radius / distance;
    }

    setJoystick(
        dx / radius * 255,
        dy / radius * 255
    );
}

joystick.addEventListener("pointerdown", event => {

    if (!enabled || pointer !== null) return;

    pointer = event.pointerId;

    keys.clear();

    joystick.setPointerCapture(pointer);

    calculateJoystick(event);

    sendCommand();
});

joystick.addEventListener("pointermove", event => {

    if (enabled && pointer === event.pointerId)

        calculateJoystick(event);
});

[
    "pointerup",
    "pointercancel",
    "lostpointercapture"
].forEach(name => {

    joystick.addEventListener(name, event => {

        if (pointer === event.pointerId) {

            centerJoystick();

            sendCommand();
        }
    });
});

// KEYBOARD CONTROL

const keyMap = {

    w: "up",
    s: "down",
    a: "left",
    d: "right",

    ArrowUp: "up",
    ArrowDown: "down",
    ArrowLeft: "left",
    ArrowRight: "right"
};

function updateKeyboard() {

    if (pointer !== null) return;

    let horizontal =
        Number(keys.has("right")) -
        Number(keys.has("left"));

    let vertical =
        Number(keys.has("up")) -
        Number(keys.has("down"));

    setJoystick(
        horizontal * 180,
        vertical * 180
    );
}

window.addEventListener("keydown", event => {

    if (!enabled ||
        event.target.tagName === "INPUT" ||
        !keyMap[event.key]) return;

    event.preventDefault();

    keys.add(keyMap[event.key]);

    updateKeyboard();

    sendCommand();
});

window.addEventListener("keyup", event => {

    if (!keyMap[event.key]) return;

    keys.delete(keyMap[event.key]);

    updateKeyboard();

    sendCommand();
});

// HTTP COMMUNICATION

async function sendCommand() {

    if (busy) return;

    busy = true;

    const controller = new AbortController();

    const timer = setTimeout(
        () => controller.abort(), 400
    );

    try {

        let url = "/status";

        let options = {

            signal: controller.signal,

            cache: "no-store"
        };

        const stopping = stopPending;

        if (stopping) {

            url = "/stop";

            options.method = "POST";

        } else if (enabled) {

            url = "/drive";

            options.method = "POST";

            options.body = new URLSearchParams({x, y});
        }

        let response = await fetch(url, options);

        if (!response.ok)

            throw new Error("Request failed");

        let data = await response.json();

        updateDashboard(data);

        online = true;

        document.getElementById("connection").innerText =
            "ESP32 Connected";

        if (stopping)

            stopPending = false;

    } catch (error) {

        online = false;

        enabled = false;

        stopPending = true;

        centerJoystick();

        document.getElementById("connection").innerText =
            "Connection Lost";

        document.getElementById("driveStatus").innerText =
            "Drive locked";

        document.getElementById("radarStatus").innerText =
            "Connection lost";

        document.getElementById("rawRadar").innerText =
            "GPIO 34: Unknown";

        document.getElementById("radar")
                .classList.remove("active");

        document.getElementById("leftSpeed").innerText =
            "--";

        document.getElementById("rightSpeed").innerText =
            "--";

    } finally {

        clearTimeout(timer);

        busy = false;
    }
}

// LIVE DASHBOARD UPDATES

function updateDashboard(data) {

    document.getElementById("leftSpeed").innerText =
        Math.round(data.left / 255 * 100) + "%";

    document.getElementById("rightSpeed").innerText =
        Math.round(data.right / 255 * 100) + "%";

    document.getElementById("rawRadar").innerText =
        "GPIO 34: " + (data.radar ? "HIGH" : "LOW");

    const radar = document.getElementById("radar");

    const status = document.getElementById("radarStatus");

    if (!data.scanning) {

        radar.classList.remove("active");

        status.innerText = "Scanning paused";

    } else if (data.radar) {

        radar.classList.add("active");

        status.innerText = "MOTION DETECTED";

    } else {

        radar.classList.remove("active");

        status.innerText = "No motion detected";
    }
}

// OPENCV VIDEO INTEGRATION

function connectCamera() {

    let url = document.getElementById("cameraURL").value;

    document.getElementById("camera").src = url;
}

// CONNECTION SAFETY

window.addEventListener("blur", lockDrive);

document.addEventListener("visibilitychange", () => {

    if (document.hidden)

        lockDrive();
});

setInterval(sendCommand, 125);

sendCommand();

</script>

</body>
</html>

)ROVER";
