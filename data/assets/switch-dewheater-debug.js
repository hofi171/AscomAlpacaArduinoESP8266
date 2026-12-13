(() => {
  const root = window.location.pathname.replace(/\/dewheater\/debug$/, "");
  document.querySelectorAll("[data-link]").forEach((anchor) => {
    anchor.href = anchor.dataset.link === "home" ? `${root}/setup` : `${root}/setup?bank=2`;
  });
  const error = document.getElementById("load-error");
  const heaterContainer = document.getElementById("dew-heaters");
  const entryContainer = document.getElementById("debug-entries");

  function addText(parent, tag, text) {
    const element = document.createElement(tag);
    element.textContent = text;
    parent.appendChild(element);
  }

  async function refresh() {
    try {
      const response = await fetch("/api/ui/switch/debug", { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();

      heaterContainer.replaceChildren();
      data.dew_heaters.forEach((heater) => {
        addText(heaterContainer, "h3", `Dew Heater ${heater.slot}`);
        addText(heaterContainer, "p",
          `Switch ${heater.switch} controls the heater; switch ${heater.temp_switch} reports heater temperature.`);
        addText(heaterContainer, "p", heater.initialized
          ? `Current Heater Temperature: ${heater.temperature} °C; Current Dew Point: ${heater.dew_point} °C`
          : "Dew Heater not initialized.");
      });

      entryContainer.replaceChildren();
      if (data.entries.length === 0) {
        addText(entryContainer, "p", "No debug data available.");
      } else {
        data.entries.forEach((entry) => {
          addText(entryContainer, "p",
            `${entry.milliseconds}ms - ${entry.error_code} P1:${entry.parameter1} P2:${entry.parameter2} P3:${entry.parameter3} P4:${entry.parameter4}`);
        });
      }
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load Dew Heater debug data: ${exception.message}`;
      error.hidden = false;
    }
  }

  refresh();
  window.setInterval(refresh, 3000);
})();
