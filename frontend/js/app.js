/**
 * Cargo V3 Web Control Client — strict MAC routing over FastAPI WebSocket.
 */
(() => {
  const MAC_RE = /^([0-9A-F]{2}:){5}[0-9A-F]{2}$/;

  const el = {
    serverDot: document.getElementById("serverDot"),
    connPill: document.getElementById("connPill"),
    macSelect: document.getElementById("macSelect"),
    macInput: document.getElementById("macInput"),
    btnBindMac: document.getElementById("btnBindMac"),
    btnSimToggle: document.getElementById("btnSimToggle"),
    activeMacBadge: document.getElementById("activeMacBadge"),
    vxVal: document.getElementById("vxVal"),
    wzVal: document.getElementById("wzVal"),
    speedSlider: document.getElementById("speedSlider"),
    speedLabel: document.getElementById("speedLabel"),
    btnEstop: document.getElementById("btnEstop"),
    btnStopCenter: document.getElementById("btnStopCenter"),
    chkObstacleGuard: document.getElementById("chkObstacleGuard"),
    btnHorn: document.getElementById("btnHorn"),
    ledModeGroup: document.getElementById("ledModeGroup"),
    guardStatusBadge: document.getElementById("guardStatusBadge"),
    tofL: document.getElementById("tofL"),
    tofM: document.getElementById("tofM"),
    tofR: document.getElementById("tofR"),
    usFront: document.getElementById("usFront"),
    barTofL: document.getElementById("barTofL"),
    barTofM: document.getElementById("barTofM"),
    barTofR: document.getElementById("barTofR"),
    barUs: document.getElementById("barUs"),
    rpmL: document.getElementById("rpmL"),
    rpmR: document.getElementById("rpmR"),
    barPwmL: document.getElementById("barPwmL"),
    barPwmR: document.getElementById("barPwmR"),
    eventLog: document.getElementById("eventLog"),
    btnClearLog: document.getElementById("btnClearLog"),
    rssiBadge: document.getElementById("rssiBadge"),
    battV: document.getElementById("battV"),
    battA: document.getElementById("battA"),
    battW: document.getElementById("battW"),
    battPct: document.getElementById("battPct"),
    barBatt: document.getElementById("barBatt"),
    compassNeedle: document.getElementById("compassNeedle"),
    headingDeg: document.getElementById("headingDeg"),
    pitchDeg: document.getElementById("pitchDeg"),
    rollDeg: document.getElementById("rollDeg"),
    yawDeg: document.getElementById("yawDeg"),
    wdStatus: document.getElementById("wdStatus"),
    gpsFixBadge: document.getElementById("gpsFixBadge"),
    gpsSats: document.getElementById("gpsSats"),
    gpsLat: document.getElementById("gpsLat"),
    gpsLon: document.getElementById("gpsLon"),
    gpsSpeed: document.getElementById("gpsSpeed"),
  };

  let ws = null;
  let reconnectTimer = null;
  let selectedMac = localStorage.getItem("cargo_v3_mac") || "";
  let currentVx = 0;
  let currentWz = 0;
  let estopActive = false;
  let simEnabled = false;
  const pressedKeys = new Set();

  function log(msg) {
    const ts = new Date().toLocaleTimeString("vi-VN", { hour12: false });
    el.eventLog.textContent = `[${ts}] ${msg}\n` + el.eventLog.textContent.slice(0, 2600);
  }

  function normalizeMac(raw) {
    return (raw || "").trim().replace(/-/g, ":").toUpperCase();
  }

  function wsUrl() {
    const proto = location.protocol === "https:" ? "wss:" : "ws:";
    const base = `${proto}//${location.host}/ws/web`;
    return selectedMac && MAC_RE.test(selectedMac) ? `${base}?mac=${encodeURIComponent(selectedMac)}` : base;
  }

  function sendJson(obj) {
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(JSON.stringify(obj));
      return true;
    }
    return false;
  }

  function bindMac(rawMac) {
    const norm = normalizeMac(rawMac);
    if (!MAC_RE.test(norm)) {
      log(`LỖI: Địa chỉ MAC không hợp lệ "${rawMac}" (chuẩn AA:BB:CC:DD:EE:FF)`);
      el.macInput.focus();
      return;
    }
    selectedMac = norm;
    localStorage.setItem("cargo_v3_mac", norm);
    el.macInput.value = norm;
    el.activeMacBadge.textContent = `MAC: ${norm}`;
    sendJson({ type: "select_mac", mac: norm });
    log(`Đã khóa điều khiển tới MAC ${norm}`);
  }

  function connectWs() {
    if (ws) {
      try { ws.close(); } catch (_) {}
    }
    ws = new WebSocket(wsUrl());
    el.connPill.textContent = "WS: Đang kết nối...";
    el.serverDot.className = "brand-dot";

    ws.onopen = () => {
      el.connPill.textContent = "WS: Đã kết nối";
      el.serverDot.className = "brand-dot online";
      log("Đã kết nối FastAPI WebSocket.");
      if (selectedMac && MAC_RE.test(selectedMac)) {
        el.macInput.value = selectedMac;
        el.activeMacBadge.textContent = `MAC: ${selectedMac}`;
        sendJson({ type: "select_mac", mac: selectedMac });
      }
      sendJson({ type: "list_devices" });
    };

    ws.onmessage = (evt) => {
      const msg = JSON.parse(evt.data);
      if (msg.type === "device_list") {
        renderDeviceList(msg.devices || []);
      } else if (msg.type === "telemetry" && msg.data) {
        if (!selectedMac || msg.data.mac === selectedMac) {
          renderTelemetry(msg.data);
        }
      } else if (msg.type === "cmd_ack" && !msg.delivered) {
        log(`Cảnh báo MAC ${msg.mac}: ${msg.reason}`);
      } else if (msg.type === "error") {
        log(`Server báo lỗi: ${msg.detail}`);
      }
    };

    ws.onclose = () => {
      el.connPill.textContent = "WS: Mất kết nối";
      el.serverDot.className = "brand-dot offline";
      clearTimeout(reconnectTimer);
      reconnectTimer = setTimeout(connectWs, 2000);
    };
  }

  function renderDeviceList(devices) {
    const prev = selectedMac;
    el.macSelect.innerHTML = "";
    if (!devices.length) {
      el.macSelect.innerHTML = `<option value="">-- Chưa có ESP online --</option>`;
    } else {
      const placeholder = document.createElement("option");
      placeholder.value = "";
      placeholder.textContent = `-- Chọn 1 trong ${devices.length} xe --`;
      el.macSelect.appendChild(placeholder);
      for (const d of devices) {
        const opt = document.createElement("option");
        opt.value = d.mac;
        const st = d.online ? "ONLINE" : "OFFLINE";
        opt.textContent = `${d.mac} · ${d.name} (${st})`;
        el.macSelect.appendChild(opt);
      }
    }

    // Auto-select first online device if none locked yet
    const onlineDev = devices.find((d) => d.online);
    if (!prev && onlineDev) {
      bindMac(onlineDev.mac);
    }
    if (selectedMac) {
      el.macSelect.value = selectedMac;
    }

    const simDev = devices.find((d) => d.simulated && d.online);
    simEnabled = Boolean(simDev);
    el.btnSimToggle.textContent = `ESP Giả lập: ${simEnabled ? "BẬT" : "TẮT"}`;
    el.btnSimToggle.classList.toggle("active", simEnabled);
  }

  function updateDistBar(valEl, barEl, mm) {
    valEl.textContent = `${mm} mm`;
    const pct = Math.max(4, Math.min(100, (mm / 1200) * 100));
    barEl.style.width = `${pct}%`;
    barEl.classList.remove("warn", "danger");
    if (mm < 250) barEl.classList.add("danger");
    else if (mm < 500) barEl.classList.add("warn");
  }

  function renderTelemetry(t) {
    el.rssiBadge.textContent = `RSSI ${t.rssi} dBm`;
    updateDistBar(el.tofL, el.barTofL, t.tof_left_mm);
    updateDistBar(el.tofM, el.barTofM, t.tof_mid_mm);
    updateDistBar(el.tofR, el.barTofR, t.tof_right_mm);
    updateDistBar(el.usFront, el.barUs, t.us_front_mm);

    if (t.estop) {
      el.guardStatusBadge.textContent = "E-STOP ĐANG KÍCH";
      el.guardStatusBadge.className = "badge danger";
    } else if (t.obstacle_blocked) {
      el.guardStatusBadge.textContent = "AUTO-BRAKE VẬT CẢN";
      el.guardStatusBadge.className = "badge danger";
    } else {
      el.guardStatusBadge.textContent = "AN TOÀN";
      el.guardStatusBadge.className = "badge ok";
    }

    estopActive = Boolean(t.estop);
    el.btnEstop.classList.toggle("engaged", estopActive);
    el.btnEstop.textContent = estopActive
      ? "GỠ E-STOP · CHO PHÉP CHẠY LẠI (SPACE)"
      : "E-STOP KHẨN CẤP (SPACE)";

    el.rpmL.textContent = `${Number(t.rpm_left).toFixed(1)} RPM · PWM ${t.pwm_left}`;
    el.rpmR.textContent = `${Number(t.rpm_right).toFixed(1)} RPM · PWM ${t.pwm_right}`;
    el.barPwmL.style.width = `${Math.min(100, Math.abs(t.pwm_left) / 10.23)}%`;
    el.barPwmR.style.width = `${Math.min(100, Math.abs(t.pwm_right) / 10.23)}%`;

    el.battV.textContent = Number(t.battery_v).toFixed(2);
    el.battV.parentElement.classList.toggle("low", Boolean(t.low_battery));
    el.battA.textContent = `${Number(t.battery_a).toFixed(2)} A`;
    el.battW.textContent = `${Number(t.battery_w).toFixed(1)} W`;
    el.battPct.textContent = `${t.battery_pct}%`;
    el.barBatt.style.width = `${t.battery_pct}%`;
    el.barBatt.classList.toggle("danger", Boolean(t.low_battery));

    el.headingDeg.textContent = `${Number(t.heading_deg).toFixed(1)}°`;
    el.compassNeedle.setAttribute("transform", `rotate(${Number(t.heading_deg).toFixed(1)} 60 60)`);
    el.pitchDeg.textContent = `${Number(t.pitch_deg).toFixed(1)}°`;
    el.rollDeg.textContent = `${Number(t.roll_deg).toFixed(1)}°`;
    el.yawDeg.textContent = `${Number(t.yaw_deg).toFixed(1)}°`;
    el.wdStatus.textContent = t.watchdog_tripped ? "TRIPPED" : "OK";

    el.gpsFixBadge.textContent = t.gps_fix ? "3D FIX" : "NO FIX";
    el.gpsFixBadge.className = t.gps_fix ? "badge ok" : "badge";
    el.gpsSats.textContent = String(t.gps_sats);
    el.gpsLat.textContent = Number(t.gps_lat).toFixed(6);
    el.gpsLon.textContent = Number(t.gps_lon).toFixed(6);
    el.gpsSpeed.textContent = `${Number(t.gps_speed_kmh).toFixed(1)} km/h`;
  }

  function sendDrive(vx, wz) {
    currentVx = vx;
    currentWz = wz;
    el.vxVal.textContent = vx.toFixed(2);
    el.wzVal.textContent = wz.toFixed(2);
    if (!selectedMac) return;
    sendJson({
      type: "drive",
      mac: selectedMac,
      vx,
      wz,
      speed_limit: Number(el.speedSlider.value),
      obstacle_guard: el.chkObstacleGuard.checked,
    });
  }

  const joystick = new VirtualJoystick(document.getElementById("joystickCanvas"), (vx, wz) => {
    sendDrive(vx, wz);
  });

  // Heartbeat keep-alive every 200ms while driving (satisfies ESP 500ms watchdog)
  setInterval(() => {
    if (selectedMac && (Math.abs(currentVx) > 0.01 || Math.abs(currentWz) > 0.01)) {
      sendDrive(currentVx, currentWz);
    }
  }, 200);

  // Event bindings
  el.btnBindMac.addEventListener("click", () => bindMac(el.macInput.value));
  el.macInput.addEventListener("keydown", (e) => {
    if (e.key === "Enter") bindMac(el.macInput.value);
  });
  el.macSelect.addEventListener("change", () => {
    if (el.macSelect.value) bindMac(el.macSelect.value);
  });

  el.btnSimToggle.addEventListener("click", async () => {
    const res = await fetch(`/api/simulator/toggle?enabled=${!simEnabled}`, { method: "POST" });
    if (res.ok) {
      const data = await res.json();
      simEnabled = data.simulator_enabled;
      log(simEnabled ? `Đã bật ESP Giả lập (${data.device.mac})` : "Đã tắt ESP Giả lập.");
      if (simEnabled) bindMac(data.device.mac);
    }
  });

  el.speedSlider.addEventListener("input", () => {
    el.speedLabel.textContent = `${el.speedSlider.value}%`;
  });

  el.btnEstop.addEventListener("click", () => {
    if (!selectedMac) return log("Chưa chọn MAC ESP để E-Stop.");
    const next = !estopActive;
    joystick.setVector(0, 0, false);
    currentVx = 0; currentWz = 0;
    el.vxVal.textContent = "0.00"; el.wzVal.textContent = "0.00";
    sendJson({ type: "estop", mac: selectedMac, active: next });
    log(`${next ? "KÍCH HOẠT" : "GỠ BỎ"} E-STOP cho MAC ${selectedMac}`);
  });

  el.btnStopCenter.addEventListener("click", () => {
    joystick.setVector(0, 0, true);
  });

  el.chkObstacleGuard.addEventListener("change", () => {
    if (!selectedMac) return;
    sendJson({ type: "safety", mac: selectedMac, obstacle_guard: el.chkObstacleGuard.checked, stop_dist_mm: 250 });
    log(`Phanh vật cản <25cm: ${el.chkObstacleGuard.checked ? "BẬT" : "TẮT"}`);
  });

  el.btnHorn.addEventListener("click", () => {
    if (!selectedMac) return log("Chưa chọn MAC ESP.");
    sendJson({ type: "buzzer", mac: selectedMac, duration_ms: 180, beeps: 1 });
    log(`Còi Buzzer -> ${selectedMac}`);
  });

  el.ledModeGroup.addEventListener("click", (e) => {
    const btn = e.target.closest("[data-led]");
    if (!btn) return;
    el.ledModeGroup.querySelectorAll(".chip").forEach((c) => c.classList.remove("active"));
    btn.classList.add("active");
    if (!selectedMac) return;
    const mode = btn.dataset.led;
    sendJson({ type: "led", mac: selectedMac, mode, brightness: 96 });
    log(`Đèn NeoPixel [${mode}] -> ${selectedMac}`);
  });

  el.btnClearLog.addEventListener("click", () => {
    el.eventLog.textContent = "";
  });

  // D-Pad pointer press-and-hold
  document.querySelectorAll(".dpad-btn[data-vx]").forEach((btn) => {
    const start = () => {
      btn.classList.add("pressed");
      joystick.setVector(Number(btn.dataset.vx), Number(btn.dataset.wz), true);
    };
    const stop = () => {
      btn.classList.remove("pressed");
      joystick.setVector(0, 0, true);
    };
    btn.addEventListener("pointerdown", start);
    btn.addEventListener("pointerup", stop);
    btn.addEventListener("pointerleave", stop);
    btn.addEventListener("pointercancel", stop);
  });

  // Keyboard WASD / Arrows / Space E-Stop / H Horn
  function recomputeKeyboardDrive() {
    let vx = 0, wz = 0;
    if (pressedKeys.has("w") || pressedKeys.has("arrowup")) vx += 1;
    if (pressedKeys.has("s") || pressedKeys.has("arrowdown")) vx -= 1;
    if (pressedKeys.has("a") || pressedKeys.has("arrowleft")) wz += 1;
    if (pressedKeys.has("d") || pressedKeys.has("arrowright")) wz -= 1;
    joystick.setVector(vx, wz, true);
  }

  window.addEventListener("keydown", (e) => {
    if (document.activeElement === el.macInput) return;
    const k = e.key.toLowerCase();
    if (k === " ") {
      e.preventDefault();
      el.btnEstop.click();
      return;
    }
    if (k === "h") {
      el.btnHorn.click();
      return;
    }
    if (["w", "a", "s", "d", "arrowup", "arrowdown", "arrowleft", "arrowright"].includes(k)) {
      e.preventDefault();
      if (!pressedKeys.has(k)) {
        pressedKeys.add(k);
        recomputeKeyboardDrive();
      }
    }
  });

  window.addEventListener("keyup", (e) => {
    const k = e.key.toLowerCase();
    if (pressedKeys.delete(k)) {
      recomputeKeyboardDrive();
    }
  });

  // Init
  connectWs();
})();
