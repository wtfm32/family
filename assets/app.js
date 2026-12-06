/* Switchyard: checkmarks, progress, tabs, copy and print. No libraries. */
(function () {
  "use strict";

  // All storage access is wrapped so the page still works when storage is blocked.
  var store = {
    get: function (k) { try { return window.localStorage.getItem(k); } catch (e) { return null; } },
    set: function (k, v) { try { window.localStorage.setItem(k, v); return true; } catch (e) { return false; } },
    del: function (k) { try { window.localStorage.removeItem(k); } catch (e) { /* ignore */ } },
    keys: function (prefix) {
      var out = [];
      try {
        var ls = window.localStorage;
        for (var i = 0; i < ls.length; i++) {
          var k = ls.key(i);
          if (k && k.indexOf(prefix) === 0) { out.push(k); }
        }
      } catch (e) { /* ignore */ }
      return out;
    },
    works: function () {
      try {
        var t = "eml:test";
        window.localStorage.setItem(t, "1");
        window.localStorage.removeItem(t);
        return true;
      } catch (e) { return false; }
    }
  };

  function all(root, sel) { return Array.prototype.slice.call(root.querySelectorAll(sel)); }

  function setBar(scope, done, total) {
    all(scope, ".bar").forEach(function (bar) {
      var pct = total > 0 ? Math.round((done * 100) / total) : 0;
      bar.setAttribute("aria-valuemax", String(total));
      bar.setAttribute("aria-valuenow", String(done));
      var fill = bar.querySelector(".bar-fill");
      if (fill) { fill.style.width = pct + "%"; }
    });
    all(scope, ".bar-text").forEach(function (t) {
      t.textContent = done + " of " + total + " steps done";
    });
  }

  // Index page: one progress bar per project card.
  all(document, ".proj-card[data-id]").forEach(function (card) {
    var total = parseInt(card.getAttribute("data-total"), 10) || 0;
    var prefix = "eml:" + card.getAttribute("data-id") + ":";
    var done = store.keys(prefix).filter(function (k) { return store.get(k) === "1"; }).length;
    setBar(card, Math.min(done, total), total);
  });

  // Guide pages: step checkboxes, progress, reset.
  all(document, "[data-guide]").forEach(function (guide) {
    var id = guide.getAttribute("data-guide");
    var boxes = all(guide, "input.step-check");
    var warn = guide.querySelector(".storage-warning");
    if (warn && !store.works()) { warn.hidden = false; }

    function refresh() {
      var done = 0;
      boxes.forEach(function (b) {
        var card = b.closest(".step");
        if (b.checked) { done++; }
        if (card) { card.classList.toggle("done", b.checked); }
      });
      setBar(guide, done, boxes.length);
    }
    boxes.forEach(function (b) {
      var key = b.getAttribute("data-key");
      b.checked = store.get(key) === "1";
      b.addEventListener("change", function () {
        if (b.checked) { store.set(key, "1"); } else { store.del(key); }
        refresh();
      });
    });
    all(guide, "[data-reset]").forEach(function (btn) {
      btn.addEventListener("click", function () {
        if (!window.confirm("Remove all checkmarks for this guide? This cannot be undone.")) { return; }
        store.keys("eml:" + id + ":").forEach(function (k) { store.del(k); });
        boxes.forEach(function (b) { b.checked = false; });
        refresh();
      });
    });
    refresh();

    // Tabs: the chosen tab is remembered in the URL hash (#build, #wiring, #code).
    var tabs = all(guide, "[role=tab]");
    var panels = all(guide, "[role=tabpanel]");
    if (tabs.length) {
      var names = tabs.map(function (t) { return t.getAttribute("data-tab"); });
      var show = function (name, focus) {
        tabs.forEach(function (t) {
          var on = t.getAttribute("data-tab") === name;
          t.setAttribute("aria-selected", on ? "true" : "false");
          t.setAttribute("tabindex", on ? "0" : "-1");
          if (on && focus) { t.focus(); }
        });
        panels.forEach(function (p) { p.hidden = p.getAttribute("data-panel") !== name; });
      };
      var fromHash = function () {
        var h = window.location.hash.replace("#", "");
        return names.indexOf(h) >= 0 ? h : names[0];
      };
      tabs.forEach(function (t, i) {
        t.addEventListener("click", function () {
          var name = t.getAttribute("data-tab");
          show(name, false);
          try { window.history.replaceState(null, "", "#" + name); } catch (e) { window.location.hash = name; }
        });
        t.addEventListener("keydown", function (ev) {
          var j = null;
          if (ev.key === "ArrowRight") { j = (i + 1) % tabs.length; }
          if (ev.key === "ArrowLeft") { j = (i + tabs.length - 1) % tabs.length; }
          if (j !== null) {
            ev.preventDefault();
            var name = tabs[j].getAttribute("data-tab");
            show(name, true);
            try { window.history.replaceState(null, "", "#" + name); } catch (e) { /* ignore */ }
          }
        });
      });
      window.addEventListener("hashchange", function () { show(fromHash(), false); });
      show(fromHash(), false);
    }
  });

  // Copy buttons for sketches.
  function fallbackCopy(text) {
    var ta = document.createElement("textarea");
    ta.value = text;
    ta.setAttribute("readonly", "");
    ta.style.position = "fixed";
    ta.style.top = "0";
    ta.style.opacity = "0";
    document.body.appendChild(ta);
    ta.select();
    var ok = false;
    try { ok = document.execCommand("copy"); } catch (e) { ok = false; }
    document.body.removeChild(ta);
    return ok;
  }
  all(document, "[data-copy]").forEach(function (btn) {
    var status = btn.parentNode.querySelector(".copy-status");
    function say(msg) {
      if (status) { status.textContent = msg; }
      window.setTimeout(function () { if (status) { status.textContent = ""; } }, 2500);
    }
    btn.addEventListener("click", function () {
      var el = document.getElementById(btn.getAttribute("data-copy"));
      if (!el) { return; }
      var text = el.textContent;
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(
          function () { say("Copied"); },
          function () { say(fallbackCopy(text) ? "Copied" : "Could not copy. Use Download instead."); }
        );
      } else {
        say(fallbackCopy(text) ? "Copied" : "Could not copy. Use Download instead.");
      }
    });
  });

  // Print button.
  all(document, "[data-print]").forEach(function (btn) {
    btn.addEventListener("click", function () { window.print(); });
  });
})();
