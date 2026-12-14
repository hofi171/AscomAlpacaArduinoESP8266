(() => {
  const error = document.getElementById("load-error");
  const notice = new URLSearchParams(window.location.search).get("notice");
  if (notice) {
    const output = document.getElementById("notice");
    output.textContent = notice.replace(/<br\s*\/?>/gi, "\n").replace(/<[^>]*>/g, "");
    output.hidden = false;
  }
  let formDirty = false;
  document.querySelectorAll("form").forEach((form) => {
    form.action = window.location.pathname;
    form.addEventListener("input", () => { formDirty = true; });
    form.addEventListener("change", () => { formDirty = true; });
  });

  const modeNames = [
    "Full Step (1)",
    "Half Step (1/2)",
    "Quarter Step (1/4)",
    "Eighth Step (1/8)",
    "Sixteenth Step (1/16)",
    "Full Step 2-Phase"
  ];
  const setText = (id, value) => {
    document.getElementById(id).textContent = value;
  };

  async function refresh() {
    try {
      const response = await fetch("/api/ui/focuser/data", { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      setText("device_name", data.device_name);
      setText("position_display", `${data.position} steps`);
      setText("temperature_display", `${Number(data.temperature).toFixed(2)} °C`);
      setText("temperature_valid_display", data.temperature_valid ? "Valid" : "Invalid");
      setText("raw_temperature_display", `${Number(data.raw_temperature).toFixed(2)} °C`);
      setText("temperature_offset_display", `${Number(data.temperature_offset).toFixed(2)} °C`);
      setText("temp_pin_display", `GPIO ${data.temp_pin}`);
      setText("max_step_display", `${data.max_step} steps`);
      setText("step_size_display", `${Number(data.step_size).toFixed(2)} microns`);
      setText("led_display", data.led_disabled ? "Disabled" : "Enabled");
      setText("moving_display", data.moving ? "Yes" : "No");
      setText("wifi_mode", data.wifi_mode);
      setText("wifi_ssid_display", data.wifi_ssid);
      setText("wifi_ip", data.wifi_ip);
      setText("wifi_signal", data.wifi_signal ? `${data.wifi_signal} dBm` : "N/A");
      setText("hostname", data.hostname);
      setText("stepper_mode_display", modeNames[data.stepper_mode] || "Unknown");
      [1, 2, 3, 4].forEach((pin) => setText(`pin${pin}_display`, `GPIO ${data[`pin${pin}`]}`));
      if (!formDirty) {
        document.querySelectorAll("form [name]").forEach((input) => {
          if (document.activeElement === input || input.name === "wifi_password") return;
          if (input.type === "checkbox") input.checked = Boolean(data[input.name]);
          else if (input.name === "wifi_ssid") input.value = data.wifi_config_ssid;
          else if (Object.prototype.hasOwnProperty.call(data, input.name)) input.value = data[input.name];
        });
      }
      document.querySelector("[name=position]").max = data.max_step;
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load Focuser data: ${exception.message}`;
      error.hidden = false;
    }
  }
  refresh();
  window.setInterval(refresh, 3000);
})();
