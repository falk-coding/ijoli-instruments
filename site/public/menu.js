// Menyn på telefon: öppna, stäng med knappen, Escape, tryck utanför eller val.
{const h=document.querySelector('.top0'),b=h.querySelector('.mb'),set=o=>{h.classList.toggle('open',o);b.setAttribute('aria-expanded',o);b.textContent=o?'Close':'Menu';};
b.addEventListener('click',()=>set(!h.classList.contains('open')));
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&h.classList.contains('open')){set(false);b.focus();}});
document.addEventListener('click',e=>{if(h.classList.contains('open')&&(!h.contains(e.target)||e.target.closest('a')))set(false);});}
