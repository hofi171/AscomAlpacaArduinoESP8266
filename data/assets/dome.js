(() => {
  const dataUrl = "/api/ui/dome/data";
  const requestedPage = new URLSearchParams(window.location.search).get("page") || "";
  const page = ["", "settings", "gpio", "polarity", "sensors"].includes(requestedPage)
    ? requestedPage
    : "";
  const formAction = window.location.pathname;
  const notice = document.getElementById("notice");
  const loadError = document.getElementById("load-error");
  let formDirty = false;

  document.querySelectorAll("[data-page]").forEach((section) => {
    section.hidden = section.dataset.page !== page;
  });
  document.querySelectorAll("[data-page-link]").forEach((link) => {
    const active = link.dataset.pageLink === page;
    link.classList.toggle("active", active);
    if (active) link.setAttribute("aria-current", "page");
  });
  document.querySelectorAll("form").forEach((form) => {
    form.action = formAction + (page ? `?page=${encodeURIComponent(page)}` : "");
    form.addEventListener("input", () => { formDirty = true; });
    form.addEventListener("change", () => { formDirty = true; });
  });
  if (requestedPage !== page) window.history.replaceState(null, "", window.location.pathname);

  const noticeValue = new URLSearchParams(window.location.search).get("notice");
  if (noticeValue) {
    notice.textContent = noticeValue
      .replace(/<br\s*\/?>/gi, "\n")
      .replace(/<[^>]*>/g, "");
    notice.hidden = false;
  }

  const setText = (id, value) => {
    document.getElementById(id).textContent = value;
  };

  async function refresh() {
    try {
      const response = await fetch(dataUrl, { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();

      if (!formDirty) {
        document.querySelectorAll("form [name]").forEach((input) => {
          if (document.activeElement === input || input.name === "wifi_password") return;
          if (input.type === "checkbox") {
            input.checked = Boolean(data[input.name]);
          } else if (Object.prototype.hasOwnProperty.call(data, input.name)) {
            input.value = data[input.name];
          }
        });
      }

      setText("current_azimuth_display", `${Number(data.current_azimuth).toFixed(2)}°`);
      setText("current_altitude_display", `${Number(data.current_altitude).toFixed(2)}°`);
      setText("slewing_display", data.slewing ? "Yes" : "No");
      setText("shutter_status_display", data.shutter_status);
      setText(
        "mount_parked_display",
        data.mount_parked_sensor_pin < 0
          ? "Disabled"
          : data.mount_parked_sensor_active ? "Active" : "Inactive"
      );
      setText("mcp23017_display", data.mcp23017_available ? "Connected" : "Disconnected");
      loadError.hidden = true;
    } catch (error) {
      loadError.textContent = `Unable to load Dome data: ${error.message}`;
      loadError.hidden = false;
    }
  }

  refresh();
  window.setInterval(refresh, 3000);
})();
