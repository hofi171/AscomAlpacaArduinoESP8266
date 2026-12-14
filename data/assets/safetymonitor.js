(() => {
  const error = document.getElementById("load-error");
  const notice = new URLSearchParams(window.location.search).get("notice");
  if (notice) {
    document.getElementById("notice").textContent = notice
      .replace(/<br\s*\/?>/gi, "\n")
      .replace(/<[^>]*>/g, "");
    document.getElementById("notice").hidden = false;
  }
  const form = document.querySelector("form");
  let formDirty = false;
  form.addEventListener("input", () => { formDirty = true; });
  form.addEventListener("change", () => { formDirty = true; });
  form.action = window.location.pathname;

  const showStatus = (id, safe) => {
    const element = document.getElementById(id);
    element.textContent = safe ? "SAFE" : "UNSAFE";
    element.className = safe ? "safe" : "unsafe";
  };

  async function refresh() {
    try {
      const response = await fetch("/api/ui/safetymonitor/data", { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      document.getElementById("device_name").textContent = data.device_name;
      document.getElementById("pin_display").textContent = `pin ${data.sensor_pin}`;
      const input = document.querySelector("[name=sensor_pin]");
      if (!formDirty && document.activeElement !== input) input.value = data.sensor_pin;
      showStatus("overall_status", data.overall_safe);
      showStatus("weather_status", data.weather_safe);
      showStatus("power_status", data.power_safe);
      showStatus("hardware_status", data.hardware_safe);
      showStatus("dome_status", data.dome_safe);
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load Safety Monitor data: ${exception.message}`;
      error.hidden = false;
    }
  }

  refresh();
  window.setInterval(refresh, 3000);
})();
