(() => {
  const match = window.location.pathname.match(/\/dewheater\/(\d+)$/);
  const slot = match ? Number(match[1]) : 1;
  const switchId = slot === 2 ? 5 : 4;
  const root = window.location.pathname.replace(/\/dewheater\/\d+$/, "");
  document.getElementById("slot").textContent = slot;
  document.getElementById("switch_map").textContent =
    `Switch ${switchId} controls the heater; switch ${switchId + 2} reports heater temperature.`;
  const form = document.querySelector("form");
  let formDirty = false;
  form.addEventListener("input", () => { formDirty = true; });
  form.addEventListener("change", () => { formDirty = true; });
  form.action = window.location.pathname;
  document.querySelectorAll("[data-link]").forEach((anchor) => {
    anchor.href = anchor.dataset.link === "home" ? `${root}/setup` : `${root}/setup?bank=2`;
  });
  const notice = new URLSearchParams(window.location.search).get("notice");
  if (notice) {
    const output = document.getElementById("notice");
    output.textContent = notice.replace(/<br\s*\/?>/gi, "\n").replace(/<[^>]*>/g, "");
    output.hidden = false;
  }
  const error = document.getElementById("load-error");
  async function refresh() {
    try {
      const response = await fetch(`/api/ui/switch/data?id=${switchId}`, { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      const sw = data.switches.find((entry) => entry.id === switchId);
      const values = {
        dh_name: sw.name,
        dh_desc: sw.description,
        dh_mode: sw.dew_mode === 1 ? "manual" : "automatic",
        dh_offset: sw.dew_offset,
        dh_manual: sw.dew_manual,
        dh_out: sw.output_pin,
        dh_dht: sw.temp_input_pin,
        dh_htsens: sw.heater_sensor_type === 1 ? "ntc" : "ds18b20",
        dh_ds: sw.heater_temp_pin,
        dh_dsoffset: sw.heater_offset,
        dh_ntc_series: sw.ntc_series,
        dh_ntc_r0: sw.ntc_r0,
        dh_ntc_t0: sw.ntc_t0,
        dh_ntc_beta: sw.ntc_beta,
        dh_safety_min: sw.safety_min,
        dh_safety_max: sw.safety_max
      };
      Object.entries(values).forEach(([name, value]) => {
        const input = document.querySelector(`[name="${name}"]`);
        if (!formDirty && document.activeElement !== input) input.value = value;
      });
      document.getElementById("heater_temperature").value = sw.heater_temperature;
      document.getElementById("dew_point").value = sw.dew_point;
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load Dew Heater data: ${exception.message}`;
      error.hidden = false;
    }
  }
  refresh();
  window.setInterval(refresh, 3000);
})();
