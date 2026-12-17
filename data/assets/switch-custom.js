(() => {
  const root = window.location.pathname.replace(/\/customswitch\/\d+$/, "");
  const match = window.location.pathname.match(/\/customswitch\/(\d+)$/);
  const id = match ? Number(match[1]) : -1;
  const error = document.getElementById("load-error");
  const form = document.querySelector("form");
  let formDirty = false;
  form.addEventListener("input", () => { formDirty = true; });
  form.addEventListener("change", () => { formDirty = true; });
  document.getElementById("switch_id").textContent = id;
  document.querySelectorAll("[data-link]").forEach((anchor) => {
    anchor.href = anchor.dataset.link === "home" ? `${root}/setup` : `${root}/setup?bank=0`;
  });
  document.querySelectorAll("[data-name]").forEach((input) => {
    input.name = input.dataset.name + id;
  });
  document.querySelector("form").action = window.location.pathname;
  const notice = new URLSearchParams(window.location.search).get("notice");
  if (notice) {
    const output = document.getElementById("notice");
    output.textContent = notice.replace(/<br\s*\/?>/gi, "\n").replace(/<[^>]*>/g, "");
    output.hidden = false;
  }
  const typeHelp = {
    0: "GPIO Pin controls the output. Value is the switch value.",
    2: "Temp Input GPIO is the DHT22 data pin. Value is read-only ambient temperature.",
    3: "Temp Input GPIO is the DHT22 data pin. Value is read-only humidity.",
    4: "Heater Temp GPIO is the DS18B20 pin. Value is read-only temperature.",
    7: "Read-only digital input. GPIO pins 0-16 and MCP23017 pins 100-115 are supported. LOW reports Min Value; HIGH reports Max Value."
  };
  const typeSelect = document.querySelector("[data-name='swtype_']");
  const valueInput = document.querySelector("[data-name='swval_']");
  const canWriteInput = document.querySelector("[data-name='swrw_']");
  const canAsyncInput = document.querySelector("[data-name='swasync_']");
  const pwmInput = document.querySelector("[data-name='swpwm_']");
  const updateTypeControls = () => {
    const isDigitalInput = typeSelect.value === "7";
    if (isDigitalInput) {
      canWriteInput.checked = false;
      canAsyncInput.checked = false;
      pwmInput.checked = false;
    }
    canWriteInput.disabled = isDigitalInput;
    canAsyncInput.disabled = isDigitalInput;
    pwmInput.disabled = isDigitalInput;
    valueInput.readOnly = isDigitalInput || !canWriteInput.checked;
  };
  typeSelect.addEventListener("change", () => {
    document.getElementById("type-help").textContent = typeHelp[typeSelect.value] || typeHelp[0];
    updateTypeControls();
  });
  canWriteInput.addEventListener("change", updateTypeControls);

  async function refresh() {
    try {
      const response = await fetch(`/api/ui/switch/data?id=${id}`, { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      const sw = data.switches.find((entry) => entry.id === id);
      if (!sw) throw new Error("Switch data is unavailable");
      document.getElementById("switch_state").textContent = sw.value > 0 ? "ON" : "OFF";
      if (!formDirty) {
        document.querySelectorAll("[data-name]").forEach((input) => {
          const key = input.dataset.name;
          const valueKey = {
            swname_: "name", swdesc_: "description", swtype_: "type", swmin_: "min",
            swmax_: "max", swstep_: "step", swval_: "value", swpin_: "output_pin",
            swtempin_: "temp_input_pin", swheatertemp_: "heater_temp_pin",
            swrw_: "can_write", swasync_: "can_async", swpwm_: "pwm"
          }[key];
          if (!valueKey) return;
          if (input.type === "checkbox") input.checked = Boolean(sw[valueKey]);
          else input.value = sw[valueKey];
        });
        updateTypeControls();
        typeSelect.dispatchEvent(new Event("change"));
      }
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load switch data: ${exception.message}`;
      error.hidden = false;
    }
  }
  refresh();
  window.setInterval(refresh, 3000);
})();
