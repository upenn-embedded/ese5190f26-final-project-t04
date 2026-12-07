const menu = document.querySelector('.menu-toggle');
const nav = document.querySelector('.primary-nav');
menu?.addEventListener('click', () => {
  const open = menu.getAttribute('aria-expanded') !== 'true';
  menu.setAttribute('aria-expanded', String(open));
  menu.setAttribute('aria-label', open ? 'Close menu' : 'Open menu');
  nav.classList.toggle('open', open);
});
nav?.querySelectorAll('a').forEach(link => link.addEventListener('click', () => {
  menu?.setAttribute('aria-expanded', 'false');
  menu?.setAttribute('aria-label', 'Open menu');
  nav.classList.remove('open');
}));
const video = document.querySelector('#final-video');
document.querySelectorAll('.chapter').forEach(button => button.addEventListener('click', () => {
  const time = Number(button.dataset.time);
  if (!video) return;
  const seek = () => { video.currentTime = time; video.play().catch(() => {}); };
  if (video.readyState >= 1) seek();
  else { video.addEventListener('loadedmetadata', seek, { once: true }); video.load(); }
  video.scrollIntoView({ behavior: 'smooth', block: 'center' });
}));
