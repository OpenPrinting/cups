'use strict';

const menu = document.querySelector('#menu');
const links = document.querySelector('#links');
const mobile = matchMedia('(max-width: 69rem)');

function toggleMenu(open) {
  menu.hidden = !mobile.matches;
  menu.setAttribute('aria-expanded', String(open));
  links.hidden = mobile.matches && !open;
}

toggleMenu(false);
mobile.addEventListener('change', () => toggleMenu(false));
menu.onclick = () => toggleMenu(links.hidden);
links.onclick = () => toggleMenu(false);

const toc = document.querySelector('#toc');
document.querySelectorAll('article h2').forEach((heading, i) => {
  heading.id ||= 'section-' + i;
  const link = document.createElement('a');
  link.href = '#' + encodeURIComponent(heading.id);
  link.textContent = heading.textContent;
  toc.append(link);
  toc.hidden = false;
});

if (navigator.clipboard) {
  document.querySelectorAll('pre').forEach(block => {
    const button = document.createElement('button');
    button.className = 'copy';
    button.textContent = 'Copy';
    button.setAttribute('aria-live', 'polite');
    button.onclick = async () => {
      try {
        await navigator.clipboard.writeText(block.innerText);
        button.textContent = 'Copied';
      } catch {
        button.textContent = 'Copy failed — select text manually';
      }
      setTimeout(() => button.textContent = 'Copy', 2400);
    };
    block.before(button);
  });
}

const dialog = document.querySelector('dialog');
const search = document.querySelector('#search');
if (/Mac/.test(navigator.platform)) search.querySelector("kbd").textContent = "⌘ K";
const query = document.querySelector('#query');
const results = document.querySelector('#results');
const feedback = dialog.querySelector('[role=status]');
let documents;

function renderResults() {
  if (!documents) return;
  const terms = query.value.trim().toLowerCase().split(/\s+/);
  const matches = documents.filter(doc => terms.every(term => doc.words.includes(term)));
  matches.sort((a, b) => Number(b.title.toLowerCase().startsWith(terms[0])) -
                         Number(a.title.toLowerCase().startsWith(terms[0])));
  results.replaceChildren();
  feedback.textContent = matches.length ? matches.length + ' documents' : 'No matches. Try another command or topic.';
  for (const doc of matches) {
    const link = document.createElement('a');
    link.href = doc.url;
    link.textContent = doc.title;
    results.append(link);
  }
}

search.hidden = !dialog.showModal;
search.onclick = async () => {
  toggleMenu(false);
  dialog.showModal();
  query.select();
  if (documents) return;
  feedback.textContent = 'Loading documentation…';
  try {
    const response = await fetch(dialog.dataset.index).catch(() =>
      fetch(dialog.dataset.index, {mode: "same-origin", cache: "only-if-cached"}));
    if (!response.ok) throw Error();
    documents = (await response.json()).map(({title, url, text}) =>
      ({title, url, words: (title + ' ' + text).toLowerCase()}));
    renderResults();
  } catch {
    feedback.textContent = 'Search unavailable. Close and reopen to retry, or browse Documentation.';
  }
};
document.querySelector('#close').onclick = () => dialog.close();
query.oninput = renderResults;
dialog.onkeydown = event => {
  const active = document.activeElement;
  if (active !== query && !results.contains(active)) return;
  if (event.key === 'Enter' && active === query) results.firstElementChild?.click();
  if (!['ArrowDown', 'ArrowUp'].includes(event.key)) return;
  event.preventDefault();
  if (event.key === 'ArrowDown') {
    (active === query ? results.firstElementChild : active.nextElementSibling)?.focus();
  } else {
    (active === query ? results.lastElementChild : active.previousElementSibling || query)?.focus();
  }
};
document.addEventListener('keydown', event => {
  if (event.key === 'Escape' && !menu.hidden && !links.hidden) {
    toggleMenu(false);
    menu.focus();
  }
  if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'k' && !search.hidden) {
    event.preventDefault();
    if (!dialog.open) search.click();
  }
});
