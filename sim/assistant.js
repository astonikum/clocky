const clock = document.querySelector('.clock');
const assistant = document.querySelector('.assistant');
const close = document.querySelector('.close');
const mic = document.querySelector('.mic');
const chat = document.querySelector('.chat');
const transcript = document.querySelector('.transcript');
const status = document.querySelector('.status');

const SpeechRecognition = window.SpeechRecognition || window.webkitSpeechRecognition;
mic.disabled = !SpeechRecognition;
let recognition;
let holdTimer;
let pointerId;

function showAssistant() {
  assistant.hidden = false;
  clock.tabIndex = -1;
  close.focus({ preventScroll: true });
}

function setListening(listening) {
  assistant.toggleAttribute('data-listening', listening);
  mic.setAttribute('aria-pressed', listening);
  mic.setAttribute('aria-label', listening ? 'Выключить микрофон' : 'Включить микрофон');
  transcript.readOnly = listening;
  transcript.placeholder = listening ? 'Я слушаю…' : 'Напишите вопрос';
}

function stopListening() {
  const active = recognition;
  recognition = undefined;
  active?.abort();
  setListening(false);
}

function startListening() {
  if (recognition || assistant.hidden) return;
  if (!SpeechRecognition) {
    status.textContent = 'Распознавание голоса недоступно';
    return;
  }

  const session = new SpeechRecognition();
  const prefix = transcript.value.trim();
  recognition = session;
  session.lang = 'ru-RU';
  session.interimResults = true;
  session.continuous = true;
  status.textContent = '';
  setListening(true);

  session.onresult = ({ results }) => {
    if (recognition !== session) return;
    const words = Array.from(results, result => result[0].transcript.trim());
    transcript.value = [prefix, ...words].filter(Boolean).join(' ');
    transcript.scrollTop = transcript.scrollHeight;
  };

  session.onerror = ({ error }) => {
    if (recognition !== session) return;
    status.textContent = error === 'not-allowed' ? 'Разрешите доступ к микрофону' :
      error === 'no-speech' ? 'Нажмите на микрофон и попробуйте ещё раз' : 'Голос недоступен. Можно написать вопрос.';
  };

  session.onend = () => {
    if (recognition !== session) return;
    recognition = undefined;
    setListening(false);
  };

  try {
    session.start();
  } catch {
    session.onerror({ error: 'unavailable' });
    session.onend();
  }
}

function cancelHold() {
  clearTimeout(holdTimer);
  pointerId = undefined;
}

clock.addEventListener('pointerdown', event => {
  if (!event.isPrimary || event.button !== 0 || !assistant.hidden) return;
  pointerId = event.pointerId;
  clock.setPointerCapture(pointerId);
  holdTimer = setTimeout(showAssistant, 620);
});

clock.addEventListener('pointerup', event => {
  if (pointerId !== event.pointerId) return;
  cancelHold();
  if (!assistant.hidden) startListening();
});

clock.addEventListener('pointercancel', cancelHold);
clock.addEventListener('lostpointercapture', cancelHold);
clock.addEventListener('contextmenu', event => event.preventDefault());

clock.addEventListener('keydown', event => {
  if (event.code !== 'KeyA' || event.repeat || event.metaKey || event.ctrlKey || event.altKey) return;
  event.preventDefault();
  showAssistant();
  startListening();
});

function closeAssistant() {
  cancelHold();
  stopListening();
  assistant.hidden = true;
  clock.tabIndex = 0;
  clock.focus({ preventScroll: true });
}

close.addEventListener('click', closeAssistant);
assistant.addEventListener('keydown', event => {
  if (event.key === 'Escape') closeAssistant();
});
mic.addEventListener('click', () => recognition ? stopListening() : startListening());

chat.addEventListener('click', () => {
  const message = transcript.value.trim();
  stopListening();
  if (!message) return;
  const manualCopy = () => { status.textContent = 'Скопируйте текст вручную'; };
  if (navigator.clipboard) navigator.clipboard.writeText(message).catch(manualCopy);
  else manualCopy();
});

document.addEventListener('visibilitychange', () => {
  if (!document.hidden) return;
  cancelHold();
  stopListening();
});
