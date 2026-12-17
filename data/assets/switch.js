(() => {
  const root = window.location.pathname.replace(/\/setup$/, "");
  const error = document.getElementById("load-error");
  let formDirty = false;
  let renderedCustomSwitchCount = -1;
  const notice = new URLSearchParams(window.location.search).get("notice");
  if (notice) {
    const output = document.getElementById("notice");
    output.textContent = notice.replace(/<br\s*\/?>/gi, "\n").replace(/<[^>]*>/g, "");
    output.hidden = false;
  }
  document.querySelectorAll("[data-link]").forEach((anchor) => {
    const targets = {
      dht22: `${root}/dht22`,
      dew1: `${root}/dewheater/1`,
      dew2: `${root}/dewheater/2`,
      bank0: `${root}/setup?bank=0`,
      bank1: `${root}/setup?bank=1`,
      bank2: `${root}/setup?bank=2`
    };
    anchor.href = targets[anchor.dataset.link];
  });
  document.querySelectorAll("form").forEach((form) => {
    form.action = window.location.pathname;
    form.addEventListener("input", () => { formDirty = true; });
    form.addEventListener("change", () => { formDirty = true; });
  });

  async function refresh() {
    try {
      const response = await fetch("/api/ui/switch/status", { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      document.getElementById("device_name").textContent = data.device_name;
      if (renderedCustomSwitchCount !== data.custom_switch_count) {
        const customSwitchLinks = document.getElementById("custom-switch-links");
        customSwitchLinks.replaceChildren();
        for (let id = 0; id < data.custom_switch_count; id++) {
          const paragraph = document.createElement("p");
          const link = document.createElement("a");
          link.href = `${root}/customswitch/${id}`;
          link.textContent = `Custom Switch ${id}`;
          paragraph.appendChild(link);
          customSwitchLinks.appendChild(paragraph);
        }
        renderedCustomSwitchCount = data.custom_switch_count;
      }
      document.querySelectorAll("[data-dew-heaters]").forEach((element) => {
        element.hidden = !data.dew_heaters_enabled;
      });
      const ssid = document.querySelector("[name=wifi_ssid]");
      if (!formDirty && document.activeElement !== ssid) ssid.value = data.wifi_ssid;
      if (!formDirty) document.querySelector("[name=led_disable]").checked = Boolean(data.led_disabled);
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load Switch data: ${exception.message}`;
      error.hidden = false;
    }
  }
  refresh();
  window.setInterval(refresh, 3000);
})();
