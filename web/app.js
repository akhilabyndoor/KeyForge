// ================= state =================
let token = null;          // lives in memory only, never in localStorage
let mode = 'login';        // 'login' or 'setup'
let items = [];            // the last list received from the server
let editingId = null;      // null = adding, number = editing that entry
let lockMinutes = 5;
let lockTimer = null;
let typingTimer = null;

const $ = id => document.getElementById(id);
function show(id, yes) { $(id).classList.toggle('hidden', !yes); }

// ================= talking to the C++ server =================
async function api(method, url, body) {
  const opts = { method: method, headers: {} };
  if (token) opts.headers['X-Token'] = token;
  if (body !== undefined) {
    opts.headers['Content-Type'] = 'application/json';
    opts.body = JSON.stringify(body);
  }
  const res = await fetch(url, opts);
  let data = {};
  try { data = await res.json(); } catch (e) { }
  if (!res.ok) {
    if (res.status === 401 && token) lockApp('Session expired. Please log in again.');
    throw new Error(data.error || 'Request failed');
  }
  return data;
}

// ================= small helpers =================
function toast(msg, bad) {
  const t = $('toast');
  t.textContent = msg;
  t.className = 'toast show' + (bad ? ' bad' : '');
  setTimeout(() => t.classList.remove('show'), 2500);
}

const COLORS = { weak: '#dc2626', medium: '#f59e0b', strong: '#16a34a', verystrong: '#047857' };
function cssName(label) { return label.replace(' ', '').toLowerCase(); }

// fills a strength bar; r = {score, label, tips} or null to clear it
function setBar(barId, tipsId, r) {
  const bar = $(barId);
  if (!r) { bar.style.width = '0'; if (tipsId) $(tipsId).textContent = ''; return; }
  bar.style.width = (r.score / 7 * 100) + '%';
  bar.style.background = COLORS[cssName(r.label)];
  if (tipsId) $(tipsId).textContent = r.label + (r.tips.length ? ': ' + r.tips[0] : '');
}

// asks the server to rate a password, waiting 250ms after the last keystroke
function liveStrength(inputId, barId, tipsId) {
  clearTimeout(typingTimer);
  const pw = $(inputId).value;
  if (!pw) { setBar(barId, tipsId, null); return; }
  typingTimer = setTimeout(async () => {
    try { setBar(barId, tipsId, await api('POST', '/api/strength', { password: pw })); }
    catch (e) { }
  }, 250);
}

// ================= screens =================
async function start() {
  const st = await api('GET', '/api/status');
  mode = st.setup ? 'login' : 'setup';
  $('authTitle').textContent = mode === 'setup' ? 'First run: create your master password' : 'Unlock your vault';
  $('authBtn').textContent = mode === 'setup' ? 'Create vault' : 'Unlock';
  show('confirmBox', mode === 'setup');
  show('authScreen', true);
  show('appScreen', false);
  $('authPw').focus();
}

async function submitAuth() {
  const pw = $('authPw').value;
  $('authMsg').textContent = '';
  try {
    if (mode === 'setup' && pw !== $('authPw2').value) {
      $('authMsg').textContent = 'Passwords do not match';
      return;
    }
    const url = mode === 'setup' ? '/api/setup' : '/api/login';
    const d = await api('POST', url, { password: pw });
    token = d.token;
    $('authPw').value = ''; $('authPw2').value = '';
    show('authScreen', false);
    show('appScreen', true);
    resetAutoLock();
    await loadList();
  } catch (e) {
    $('authMsg').textContent = e.message;     // e.g. "Wrong password. 2 attempt(s) left"
  }
}

// clears everything from the screen and returns to the login screen
function lockApp(message) {
  token = null;
  items = [];
  $('rows').innerHTML = '';
  clearTimeout(lockTimer);
  document.querySelectorAll('.overlay').forEach(o => o.classList.add('hidden'));
  start();
  if (message) toast(message, true);
}

async function manualLock() {
  try { await api('POST', '/api/logout'); } catch (e) { }
  lockApp('Vault locked');
}

// ================= auto-lock =================
function resetAutoLock() {
  clearTimeout(lockTimer);
  if (!token) return;
  lockTimer = setTimeout(manualLock, lockMinutes * 60 * 1000);
}
['click', 'keydown', 'mousemove'].forEach(ev => document.addEventListener(ev, resetAutoLock));

// ================= dashboard table =================
async function loadList() {
  const q = encodeURIComponent($('search').value.trim());
  const cat = encodeURIComponent($('catFilter').value);
  const d = await api('GET', '/api/credentials?q=' + q + '&category=' + cat);
  items = d.items;
  $('sTotal').textContent = d.summary.total;
  $('sWeak').textContent = d.summary.weak;
  $('sReused').textContent = d.summary.reused;
  renderRows();
}

function cell(text) {
  const td = document.createElement('td');
  td.textContent = text;                 // textContent = safe from HTML injection
  return td;
}

function actionButton(text, handler, extraClass) {
  const b = document.createElement('button');
  b.textContent = text;
  if (extraClass) b.className = extraClass;
  b.addEventListener('click', handler);
  return b;
}

function renderRows() {
  const body = $('rows');
  body.innerHTML = '';
  show('empty', items.length === 0);

  items.forEach(item => {
    const tr = document.createElement('tr');
    tr.appendChild(cell(item.website));
    tr.appendChild(cell(item.username));

    const pwCell = cell('••••••••');
    pwCell.className = 'pw';
    tr.appendChild(pwCell);

    tr.appendChild(cell(item.category));

    const sCell = document.createElement('td');
    const badge = document.createElement('span');
    badge.className = 'badge ' + cssName(item.strength);
    badge.textContent = item.strength;
    sCell.appendChild(badge);
    tr.appendChild(sCell);

    const act = document.createElement('td');
    act.className = 'actions';
    act.appendChild(actionButton('Reveal', () => revealInCell(item.id, pwCell)));
    act.appendChild(actionButton('Copy', () => copyPassword(item.id)));
    act.appendChild(actionButton('Edit', () => openEntry(item)));
    act.appendChild(actionButton('Delete', () => deleteEntry(item), 'danger'));
    tr.appendChild(act);

    body.appendChild(tr);
  });
}

async function revealInCell(id, pwCell) {
  try {
    const d = await api('GET', '/api/credentials/' + id + '/reveal');
    pwCell.textContent = d.password;
    setTimeout(() => { pwCell.textContent = '••••••••'; }, 5000);   // hides again
  } catch (e) { toast(e.message, true); }
}

async function copyPassword(id) {
  try {
    const d = await api('GET', '/api/credentials/' + id + '/reveal');
    await navigator.clipboard.writeText(d.password);
    toast('Password copied');
    setTimeout(() => navigator.clipboard.writeText(''), 20000);     // clears clipboard after 20s
  } catch (e) { toast(e.message, true); }
}

async function deleteEntry(item) {
  if (!confirm('Delete ' + item.website + ' (' + item.username + ')?')) return;
  try {
    await api('DELETE', '/api/credentials/' + item.id);
    toast('Entry deleted');
    await loadList();               // ids shift after a delete, so always reload
  } catch (e) { toast(e.message, true); }
}

// ================= add / edit modal =================
function openEntry(item) {
  editingId = item ? item.id : null;
  $('entryTitle').textContent = item ? 'Edit entry' : 'Add entry';
  $('eWeb').value = item ? item.website : '';
  $('eUser').value = item ? item.username : '';
  $('eCat').value = item ? item.category : 'Social';
  $('ePw').value = '';
  $('ePw').type = 'password';
  $('eShow').textContent = 'Show';
  $('ePw').placeholder = item ? 'Leave blank to keep current password' : '';
  $('eMsg').textContent = '';
  setBar('eBar', 'eTips', null);
  show('entryModal', true);
  $('eWeb').focus();
}

async function saveEntry() {
  const body = {
    website: $('eWeb').value.trim(),
    username: $('eUser').value.trim(),
    password: $('ePw').value,
    category: $('eCat').value
  };
  try {
    if (editingId === null) await api('POST', '/api/credentials', body);
    else await api('PUT', '/api/credentials/' + editingId, body);
    show('entryModal', false);
    toast('Saved');
    await loadList();
  } catch (e) {
    $('eMsg').textContent = e.message;        // e.g. "An entry for this website..."
  }
}

async function generateInto() {
  try {
    const d = await api('GET', '/api/generate?length=16&upper=1&digits=1&symbols=1');
    $('ePw').value = d.password;
    $('ePw').type = 'text';                   // show it so the user can see what was made
    $('eShow').textContent = 'Hide';
    setBar('eBar', 'eTips', d);
  } catch (e) { $('eMsg').textContent = e.message; }
}

function toggleShow() {
  const hidden = $('ePw').type === 'password';
  $('ePw').type = hidden ? 'text' : 'password';
  $('eShow').textContent = hidden ? 'Hide' : 'Show';
}

// ================= generator modal =================
async function runGenerator() {
  const url = '/api/generate?length=' + $('gLen').value +
    '&upper=' + ($('gUp').checked ? 1 : 0) +
    '&digits=' + ($('gDig').checked ? 1 : 0) +
    '&symbols=' + ($('gSym').checked ? 1 : 0);
  try {
    const d = await api('GET', url);
    $('gOut').value = d.password;
    $('gMsg').textContent = '';
    setBar('gBar', null, d);
  } catch (e) { $('gMsg').textContent = e.message; }
}

// ================= settings modal =================
async function changeMaster() {
  $('mMsg').textContent = '';
  if ($('mNew').value !== $('mNew2').value) {
    $('mMsg').textContent = 'New passwords do not match';
    return;
  }
  try {
    await api('POST', '/api/master/change',
              { oldPassword: $('mOld').value, newPassword: $('mNew').value });
    $('mOld').value = ''; $('mNew').value = ''; $('mNew2').value = '';
    show('setModal', false);
    toast('Master password changed');
  } catch (e) { $('mMsg').textContent = e.message; }
}

// ================= wiring: which button calls which function =================
$('authBtn').addEventListener('click', submitAuth);
$('authPw').addEventListener('keydown', e => { if (e.key === 'Enter' && mode === 'login') submitAuth(); });
$('authPw2').addEventListener('keydown', e => { if (e.key === 'Enter') submitAuth(); });
$('authPw').addEventListener('input', () => { if (mode === 'setup') liveStrength('authPw', 'authBar', 'authTips'); });

$('addBtn').addEventListener('click', () => openEntry(null));
$('genBtn').addEventListener('click', () => { show('genModal', true); runGenerator(); });
$('setBtn').addEventListener('click', () => show('setModal', true));
$('lockBtn').addEventListener('click', manualLock);
$('search').addEventListener('input', () => { clearTimeout(typingTimer); typingTimer = setTimeout(loadList, 250); });
$('catFilter').addEventListener('change', loadList);

$('ePw').addEventListener('input', () => liveStrength('ePw', 'eBar', 'eTips'));
$('eGen').addEventListener('click', generateInto);
$('eShow').addEventListener('click', toggleShow);
$('eSave').addEventListener('click', saveEntry);
$('eCancel').addEventListener('click', () => show('entryModal', false));

$('gLen').addEventListener('input', () => { $('gLenText').textContent = $('gLen').value; runGenerator(); });
['gUp', 'gDig', 'gSym'].forEach(id => $(id).addEventListener('change', runGenerator));
$('gAgain').addEventListener('click', runGenerator);
$('gCopy').addEventListener('click', async () => {
  await navigator.clipboard.writeText($('gOut').value);
  toast('Copied');
});
$('gClose').addEventListener('click', () => show('genModal', false));

$('mSave').addEventListener('click', changeMaster);
$('mClose').addEventListener('click', () => show('setModal', false));
$('lockMin').addEventListener('change', () => { lockMinutes = parseInt($('lockMin').value); resetAutoLock(); });
$('darkToggle').addEventListener('change', () => document.body.classList.toggle('dark', $('darkToggle').checked));

start();