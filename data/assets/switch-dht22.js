(() => {
  const root = window.location.pathname.replace(/\/dht22$/, "");
  const form = document.querySelector("form");
  let formDirty = false;
  form.addEventListener("input", () => { formDirty = true; });
  form.addEventListener("change", () => { formDirty = true; });
  form.action = window.location.pathname;
  document.querySelectorAll("[data-link]").forEach((anchor) => {
    anchor.href = anchor.dataset.link === "home" ? `${root}/setup` : `${root}/setup?bank=1`;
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
      const response = await fetch("/api/ui/switch/data?ids=2,3,8", { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      [2, 3].forEach((id) => {
        const sw = data.switches.find((entry) => entry.id === id);
        ["name", "description", "temp_input_pin"].forEach((key) => {
          const field = key === "name" ? "dht22_name" : key === "description" ? "dht22_desc" : "dht22_pin";
          const input = document.querySelector(`[name="${field}_${id}"]`);
          if (!formDirty && document.activeElement !== input) input.value = sw[key];
        });
        document.getElementById(`value_${id}`).value = Number(sw.value).toFixed(2);
      });
      const temp = data.switches.find((entry) => entry.id === 2);
      const offset = document.querySelector("[name=dht22_offset_2]");
      if (!formDirty && document.activeElement !== offset) offset.value = temp.dht_offset;
      const dewPoint = data.switches.find((entry) => entry.id === 8);
      if (dewPoint) document.getElementById("value_8").value = Number(dewPoint.value).toFixed(2);
      else document.getElementById("dew-point").hidden = true;
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load DHT22 data: ${exception.message}`;
      error.hidden = false;
    }
  }
  refresh();
  window.setInterval(refresh, 3000);
})();
