'use strict';
const el = id => document.getElementById(id);
const strip = document.querySelector('nav');
const frames = [...strip.querySelectorAll('a')];
let active = 0;
let touch;

function show(index) {
    frames[active].removeAttribute('aria-current');
    active = (index + frames.length) % frames.length;
    const link = frames[active];
    link.setAttribute('aria-current', 'true');
    const title = link.querySelector('img').alt;
    el('scene').alt = title;
    el('scene').src = link.href;
    document.querySelector('.original').href = link.href;
    el('position').textContent = String(active + 1).padStart(2,'0');
    el('name').textContent = title;
    el('story').textContent = link.dataset.story;
    if (strip.scrollWidth > strip.clientWidth) {
        const thumb = link.getBoundingClientRect();
        const bar = strip.getBoundingClientRect();
        strip.scrollLeft += thumb.left + thumb.width/2 - bar.left - bar.width/2;
    }
}

frames.forEach((link,index) => link.addEventListener('click', e => {
    if (e.ctrlKey || e.shiftKey || e.altKey || e.metaKey) return;
    e.preventDefault();
    show(index);
    if (matchMedia('(orientation: portrait) and (max-width: 780px)').matches) window.scrollTo(0,0);
}));
el('previous').addEventListener('click', () => show(active - 1));
el('next').addEventListener('click', () => show(active + 1));
document.addEventListener('keydown', e => {
    if (e.ctrlKey || e.shiftKey || e.altKey || e.metaKey) return;
    const destination = {ArrowRight: active+1, ArrowLeft: active-1, Home: 0, End: frames.length-1}[e.key];
    if (!Number.isInteger(destination)) return;
    e.preventDefault();
    show(destination);
    if (strip.contains(document.activeElement)) frames[active].focus({preventScroll:true});
});
el('scene').addEventListener('touchstart', e => {
    touch = e.touches.length === 1 ? e.touches[0] : undefined;
}, {passive:true});
el('scene').addEventListener('touchend', e => {
    if (!touch) return;
    const dx = e.changedTouches[0].clientX - touch.clientX;
    const dy = e.changedTouches[0].clientY - touch.clientY;
    if (Math.abs(dx)>50 && Math.abs(dx)>Math.abs(dy)*2) show(active + (dx<0 ? 1 : -1));
    touch = undefined;
}, {passive:true});
