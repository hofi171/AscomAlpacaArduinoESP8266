(() => {
  const root = window.location.pathname.replace(/\/setup$/, "");
  const links = {
    home: `${root}/setup`,
    bank0: `${root}/setup?bank=0`,
    bank1: `${root}/setup?bank=1`,
    bank2: `${root}/setup?bank=2`,
    custom0: `${root}/customswitch/0`,
    custom1: `${root}/customswitch/1`,
    dht22: `${root}/dht22`,
    dew1: `${root}/dewheater/1`,
    dew2: `${root}/dewheater/2`,
    debug: `${root}/dewheater/debug`
  };
  document.querySelectorAll("[data-link]").forEach((anchor) => {
    anchor.href = links[anchor.dataset.link];
  });
})();
