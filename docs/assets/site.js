// Zowi Desktop user guide: language menu, and side menu (current section while scrolling, drawer on small screens).
// Without JavaScript the menu still works: it simply shows every entry.
(function () {
  // ── Language menu (<details>): close it on a click outside or Esc ──
  var langs = document.querySelector('details.langs');
  if (langs) {
    document.addEventListener('click', function (e) {
      if (langs.open && !langs.contains(e.target)) langs.open = false;
    });
    document.addEventListener('keydown', function (e) {
      if (e.key === 'Escape' && langs.open) { langs.open = false; langs.querySelector('summary').focus(); }
    });
  }
})();

(function () {
  var root = document.documentElement;
  var side = document.querySelector('.side');
  var btn = document.querySelector('.menu-btn');
  if (!side) return;
  root.classList.add('js');
  window.addEventListener('load', function () {
    window.requestAnimationFrame(function () { root.classList.add('js-ready'); });
  });

  // ── Drawer on small screens ─────────────────────────────────
  function setOpen(open) {
    document.body.classList.toggle('menu-open', open);
    if (btn) btn.setAttribute('aria-expanded', open ? 'true' : 'false');
  }
  if (btn) btn.addEventListener('click', function (e) {
    e.stopPropagation();
    setOpen(!document.body.classList.contains('menu-open'));
  });
  side.addEventListener('click', function (e) {
    if (e.target.closest('a')) setOpen(false);
  });
  document.addEventListener('click', function (e) {
    if (document.body.classList.contains('menu-open') && !side.contains(e.target)) setOpen(false);
  });
  document.addEventListener('keydown', function (e) {
    if (e.key === 'Escape') setOpen(false);
  });

  // ── Current section ─────────────────────────────────────────
  var links = {};
  side.querySelectorAll('a[href^="#"]').forEach(function (a) {
    links[a.getAttribute('href').slice(1)] = a;
  });
  var heads = Array.prototype.filter.call(
    document.querySelectorAll('main h2[id], main h3[id]'),
    function (h) { return links[h.id]; });
  var current = null;

  function mark() {
    var line = 120;  // a heading counts once it passes under the top bar
    var cur = null;
    for (var i = 0; i < heads.length; i++) {
      if (heads[i].getBoundingClientRect().top <= line) cur = heads[i]; else break;
    }
    if (window.innerHeight + window.scrollY >= document.body.scrollHeight - 2 && heads.length) {
      cur = heads[heads.length - 1];  // at the very end, the last section
    }
    var a = cur ? links[cur.id] : null;
    if (a === current) return;
    side.querySelectorAll('a.active').forEach(function (x) { x.classList.remove('active'); });
    side.querySelectorAll('li.open').forEach(function (x) { x.classList.remove('open'); });
    current = a;
    if (!a) return;
    a.classList.add('active');
    var section = a.closest('.side > nav > ol > li');
    if (section) {
      section.classList.add('open');
      if (section.firstElementChild !== a) section.firstElementChild.classList.add('active');
    }
    // keep the active entry visible inside the menu
    var top = a.offsetTop, box = side.clientHeight;
    if (top < side.scrollTop + 40 || top > side.scrollTop + box - 60) side.scrollTop = top - box / 3;
  }

  var waiting = false;
  window.addEventListener('scroll', function () {
    if (waiting) return;
    waiting = true;
    window.requestAnimationFrame(function () { waiting = false; mark(); });
  }, { passive: true });
  window.addEventListener('resize', mark);
  mark();
})();
