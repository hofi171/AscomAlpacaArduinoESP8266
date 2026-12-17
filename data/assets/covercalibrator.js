(() => {
  const requestedPage = new URLSearchParams(window.location.search).get("page") || "";
  const pageNames = ["", "gpio", "duration", "servo"];
  const page = pageNames.includes(requestedPage) ? requestedPage : "";
  const error = document.getElementById("load-error");
  let formDirty = false;
  document.querySelectorAll("[data-page]").forEach((section) => {
    section.hidden = section.dataset.page !== page;
  });
  document.querySelectorAll("[data-page-link]").forEach((link) => {
    const active = link.dataset.pageLink === page;
    link.classList.toggle("active", active);
    if (active) link.setAttribute("aria-current", "page");
  });
  const suffix = page ? `?page=${encodeURIComponent(page)}` : "";
  document.querySelectorAll("form").forEach((form) => {
    form.action = window.location.pathname + suffix;
    form.addEventListener("input", () => { formDirty = true; });
    form.addEventListener("change", () => { formDirty = true; });
  });
  document.querySelectorAll("[name=page]").forEach((input) => {
    input.value = page;
  });
  if (requestedPage !== page) window.history.replaceState(null, "", window.location.pathname);

  const notice = new URLSearchParams(window.location.search).get("notice");
  if (notice) {
    const output = document.getElementById("notice");
    output.textContent = notice.replace(/<br\s*\/?>/gi, "\n").replace(/<[^>]*>/g, "");
    output.hidden = false;
  }

  async function refresh() {
    try {
      const response = await fetch("/api/ui/covercalibrator/data", { cache: "no-store" });
      if (!response.ok) throw new Error(`Status request failed (${response.status})`);
      const data = await response.json();
      if (!formDirty) {
        document.querySelectorAll("form [name]").forEach((input) => {
          if (document.activeElement === input || input.name === "page" ||
              input.name === "relay_inverted_update" || input.name === "servo_update") return;
          if (input.type === "checkbox") input.checked = Boolean(data[input.name]);
          else if (Object.prototype.hasOwnProperty.call(data, input.name)) input.value = data[input.name];
        });
      }
      document.getElementById("cover_state").textContent = data.cover_state;
      document.getElementById("relay_pin_display").textContent = data.relay_pin;
      document.getElementById("relay_status_display").textContent = data.relay_status ? "On" : "Off";
      document.getElementById("cover_open_pin_display").textContent = data.cover_open_pin;
      document.getElementById("cover_close_pin_display").textContent = data.cover_close_pin;
      document.getElementById("cover_duration_display").textContent = `${data.cover_duration} ms`;
      document.getElementById("relay_inverted_display").textContent = data.relay_inverted ? "Yes" : "No";
      document.getElementById("use_servo_display").textContent = data.use_servo ? "Yes" : "No";
      document.getElementById("servo_angles_display").textContent =
        `${data.servo_open_angle} / ${data.servo_closed_angle}`;
      error.hidden = true;
    } catch (exception) {
      error.textContent = `Unable to load Cover Calibrator data: ${exception.message}`;
      error.hidden = false;
    }
  }
  refresh();
  window.setInterval(refresh, 3000);
})();
